/**
  ******************************************************************************
  * @file    led.c
  * @brief   LED控制系统实现
  * @version 1.0
  * @date    2026-03-04
  * @note    采用数据驱动方式，支持非阻塞的LED效果管理
  ******************************************************************************
  */

#include "led.h"
#include "bsp_spi.h"
#include "py32f0xx_hal.h"
#include <math.h>

/* 私有定义 ------------------------------------------------------------------*/

// 特效配置参数（硬编码宏定义）
#define NUM_LEDS 												10                // LED灯带数量
#define BREATHING_DEFAULT_BRIGHTNESS   	0.1f    					// 呼吸灯默认亮度
#define BREATHING_MAX_BRIGHTNESS       	1.0f    					// 呼吸灯最大亮度
#define BREATHING_BRIGHTNESS_STEP     	0.01f   					// 呼吸灯亮度变化步长

#define PULSING_STEP_INCREMENT        	1       					// 脉冲效果步长增量
#define PULSING_SIN_FACTOR            	0.1f    					// 脉冲效果正弦因子
#define PULSING_COLOR                 	LED_COLOR_RED  		// 脉冲颜色

#define COUNTDOWN_START_COLOR         	LED_COLOR_GREEN  	// 倒计时起始颜色
#define COUNTDOWN_END_COLOR           	LED_COLOR_BLUE    // 倒计时结束颜色

#define BREATHING_COLOR               	LED_COLOR_BLUE   	// 呼吸灯颜色

#define BLINKING_START_COLOR						LED_COLOR_RED     // 最开始红色
#define BLINKING_END_COLOR							LED_COLOR_GREEN   // 最开始红色
#define BLINKING_MIN_BRIGHTNESS   			0.0f							// 闪烁最低亮度
#define BLINKING_INTERVAL_MS   					200								// 闪烁间隔 


/* LED信息结构体 */
typedef struct {
  uint32_t color;     // GRB颜色值
  float intensity;    // 亮度值 (0.0-1.0)
} led_info_t;

/* 私有变量 ------------------------------------------------------------------*/
static led_info_t leds[NUM_LEDS];   // LED信息数组，每个元素存储一个LED的颜色和亮度

/* 私有函数原型 --------------------------------------------------------------*/
static void ws2812_send_byte(uint8_t byte);
static void ws2812_write_leds(const uint32_t *leds, uint8_t count);
static uint32_t adjust_intensity(uint32_t color, float intensity);			// 拟合颜色与亮度值给WS2812，
static uint32_t calculate_gradient(uint32_t start_color, uint32_t end_color, float progress); // 计算渐变色
static float brightness_correction(float brightness);				// 矫正亮度，时期变化线性

/* 函数实现 ------------------------------------------------------------------*/
/**
 * @brief 初始化LED控制系统
 * 
 * 此函数初始化SPI接口，设置LED缓冲区，并清除所有LED。
 */
void led_init(void)
{
  // 初始化SPI，用于与WS2812通信
  spi_config();
  
  // 清除所有LED
  led_clear_all();
}

/**
 * @brief 设置所有LED为相同颜色
 * 
 * @param color 颜色值，GRB格式 (0x00RRGGBB)
 */
void led_set_color(uint32_t color)
{
  for (uint8_t i = 0; i < NUM_LEDS; i++)
  {
    leds[i].color = color;
  }
}

/**
 * @brief 设置单个LED颜色
 * 
 * @param led_index LED索引 (0-9)
 * @param color 颜色值，GRB格式
 */
void led_set_led_color(uint8_t led_index, uint32_t color)
{
  if (led_index < NUM_LEDS) {
    leds[led_index].color = color;
  }
}

/**
 * @brief 设置所有LED亮度
 * 
 * @param intensity 亮度值 (0.0 到 1.0)
 */
void led_set_intensity(float intensity)
{
  if (intensity < 0.0f) intensity = 0.0f;
  if (intensity > 1.0f) intensity = 1.0f;
  
  for (uint8_t i = 0; i < NUM_LEDS; i++)
  {
    leds[i].intensity = intensity;
  }
}

/**
 * @brief 设置单个LED亮度
 * 
 * @param led_index LED索引 (0-9)
 * @param intensity 亮度值 (0.0 到 1.0)
 */
void led_set_led_intensity(uint8_t led_index, float intensity)
{
	if (led_index < NUM_LEDS) {
		if (intensity < 0.0f) intensity = 0.0f;
		if (intensity > 1.0f) intensity = 1.0f;
    leds[led_index].intensity = intensity;
  }
}

/**
 * @brief 清除所有LED并重置特效状态
 * 
 * 关闭所有LED，将它们设置为黑色，并重置所有特效的内部状态变量。
 */
void led_clear_all(void)
{
  // 重置所有特效状态
  led_do_breathing(true);
  led_do_pulsing(true);
  
  // 关闭所有LED
  for (uint8_t i = 0; i < NUM_LEDS; i++)
  {
    leds[i].color = LED_COLOR_OFF;
    leds[i].intensity = 0.0f;
  }
}

/**
 * @brief 使用当前缓冲区值更新LED
 * 
 * 此函数将当前LED缓冲区发送到硬件，一次性更新所有LED。
 * 应用亮度调整后，通过SPI发送数据到WS2812。
 */
void led_update(void)
{
  uint32_t adjusted_leds[NUM_LEDS];
  for (uint8_t i = 0; i < NUM_LEDS; i++)
  {
    adjusted_leds[i] = adjust_intensity(leds[i].color, leds[i].intensity);
  }
  
  ws2812_write_leds(adjusted_leds, NUM_LEDS);
}

/**
 * @brief 执行呼吸灯效果
 * 
 * 使所有LED产生呼吸灯效果，亮度逐渐变化。
 */
void led_do_breathing(bool reset)
{
  // 特效状态变量
  static float breathing_brightness = BREATHING_MAX_BRIGHTNESS;
  static int8_t breathing_direction = 1;
  
  // 重置状态
  if (reset) {
    breathing_brightness = BREATHING_MAX_BRIGHTNESS;
    breathing_direction = 1;
    return;
  }
  
  // 更新呼吸灯亮度
  breathing_brightness += breathing_direction * BREATHING_BRIGHTNESS_STEP;
  if (breathing_brightness >= BREATHING_MAX_BRIGHTNESS) {
    breathing_direction = -1;
    breathing_brightness = BREATHING_MAX_BRIGHTNESS;
  } else if (breathing_brightness <= BREATHING_DEFAULT_BRIGHTNESS) {
    breathing_direction = 1;
    breathing_brightness = BREATHING_DEFAULT_BRIGHTNESS;
  }
  
  // 设置所有LED为呼吸灯颜色和当前亮度
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    leds[i].color = BREATHING_COLOR;
    leds[i].intensity = breathing_brightness;
  }
}

/**
 * @brief 执行脉冲效果
 * 
 * 使所有LED产生脉冲效果，亮度随时间正弦变化。
 */
void led_do_pulsing(bool reset)
{
  // 特效状态变量（静态变量，封装在函数内部）
  static uint32_t pulsing_step = 0;
  
  // 重置状态
  if (reset) {
    pulsing_step = 0;
    return;
  }
  
  // 基于正弦波计算亮度
  float intensity = 0.5f + 0.5f * sin(pulsing_step * PULSING_SIN_FACTOR);
  
  // 设置所有LED为脉冲颜色和计算的亮度
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    leds[i].color = PULSING_COLOR;
    leds[i].intensity = intensity;
  }
  
  pulsing_step += PULSING_STEP_INCREMENT;
}

/**
 * @brief 执行倒计时渐变效果
 * 
 * 根据进度值从右到左点亮LED，并应用颜色渐变效果。
 * 
 * @param progress 进度值，从0.0（无LED）到1.0（所有10个LED）
 */
void led_do_countdown(float progress)
{
  if (progress < 0.0f) progress = 0.0f;
  if (progress > 1.0f) progress = 1.0f;
  
  // 计算渐变颜色
  uint32_t color = calculate_gradient(COUNTDOWN_START_COLOR, COUNTDOWN_END_COLOR, progress);
  
  // 计算LED数量和亮度
  float led_progress = progress * NUM_LEDS;
  int lit_leds = (uint8_t)led_progress; //取整，获取需要全亮的LED数量
  float partial_brightness = led_progress - lit_leds; //获取下一颗LED的亮度
  
  // 计算每个LED的状态
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    uint8_t led_index = NUM_LEDS - 1 - i; // 从最后一个LED开始
    if (i < lit_leds) {
      // 完全点亮的LED，使用渐变颜色
      leds[led_index].color = color;
      leds[led_index].intensity = 1.0f;
    } else if (i == lit_leds && partial_brightness > 0) {
      // 部分点亮的LED，使用渐变颜色和亮度矫正
      leds[led_index].color = color;
      leds[led_index].intensity = brightness_correction(partial_brightness);
    } else {
      // 未点亮的LED
      leds[led_index].color = LED_COLOR_OFF;
      leds[led_index].intensity = 0.0f;
    }
  }
}

/**
* @brief 执行不同占比，不同颜色，且闪烁的效果
 * 
 * 根据进度值计算颜色渐变，并实现闪烁效果。
 * 
 * @param progress 进度值，从0.0到1.0
 */
void led_do_blinking(float progress)
{
  if (progress < 0.0f) progress = 0.0f;
  if (progress > 1.0f) progress = 1.0f;
  
  // 计算闪烁效果
  static uint32_t last_time = 0;
  static uint8_t blink_state = 0;
  uint32_t current_time = HAL_GetTick();
  
  // 每200ms切换一次状态（5Hz）
  if (current_time - last_time >= BLINKING_INTERVAL_MS) {
    blink_state = !blink_state;
    last_time = current_time;
  }

  uint32_t color = calculate_gradient(BLINKING_START_COLOR, BLINKING_END_COLOR, progress);
  
	// 计算LED数量和亮度
  float led_progress = progress * NUM_LEDS;
  uint8_t lit_leds = (uint8_t)led_progress; //取整，获取需要全亮的LED数量
  float partial_brightness = led_progress - lit_leds; //获取下一颗LED的亮度
	
	// 计算每个LED的状态
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    if (i < lit_leds) {
      // 完全点亮的0LED，使用渐变颜色
      leds[i].color = color;
      leds[i].intensity = blink_state ? 1.0f : BLINKING_MIN_BRIGHTNESS;
    } else if (i == lit_leds && partial_brightness > 0) {
      // 部分点亮的LED，使用渐变颜色和亮度矫正
      leds[i].color = color;
      leds[i].intensity = blink_state ? brightness_correction(partial_brightness) : BLINKING_MIN_BRIGHTNESS;
    } else {
      // 未点亮的LED
      leds[i].color = LED_COLOR_OFF;
      leds[i].intensity = 0.0f;
    }
  }
}

/* 私有函数 ------------------------------------------------------------------*/
/**
 * @brief 发送一个字节到WS2812
 * 
 * 按照WS2812的时序要求，将一个字节转换为SPI数据并发送。
 * 
 * @param byte 要发送的字节
 */
static void ws2812_send_byte(uint8_t byte)
{
  uint8_t spi_data[8] = {0};
  
  for (uint8_t i = 0; i < 8; i++)
  {
    if (byte & (1 << (7 - i)))
    {
      spi_data[i] = 0xE0; // 发送'1'位: 1110
    }
    else
    {
      spi_data[i] = 0x80; // 发送'0'位: 1000
    }
  }
  
  spi_transmit(spi_data, 8);
}

/**
 * @brief 发送LED数据到WS2812
 * 
 * 将LED颜色数据发送到WS2812，每个LED发送GRB格式的颜色数据。
 * 
 * @param leds LED颜色数据数组
 * @param count LED数量
 */
static void ws2812_write_leds(const uint32_t *leds, uint8_t count)
{
  for (uint8_t i = 0; i < count; i++)
  {
    uint32_t color = leds[i];
    
    uint8_t green = (color >> 16) & 0xFF;
    uint8_t red = (color >> 8) & 0xFF;
    uint8_t blue = color & 0xFF;
    
    ws2812_send_byte(green);
    ws2812_send_byte(red);
    ws2812_send_byte(blue);
  }
  
  HAL_Delay(1); // 等待复位时间（至少50us）
}

/**
 * @brief 调整颜色亮度
 * 
 * 根据亮度值调整颜色的RGB分量，使颜色变暗或变亮。
 * 
 * @param color 原始颜色
 * @param intensity 亮度值 (0.0-1.0)
 * @return 调整后的颜色
 */
static uint32_t adjust_intensity(uint32_t color, float intensity)
{
  uint8_t red = (color >> 8) & 0xFF;
  uint8_t green = (color >> 16) & 0xFF;
  uint8_t blue = color & 0xFF;
  
  red = (uint8_t)(red * intensity);
  green = (uint8_t)(green * intensity);
  blue = (uint8_t)(blue * intensity);
  
  return (green << 16) | (red << 8) | blue;
}

/**
 * @brief 计算渐变颜色
 * 
 * 在起始颜色和结束颜色之间进行线性插值，计算指定进度的颜色。
 * 
 * @param start_color 起始颜色
 * @param end_color 结束颜色
 * @param progress 进度值 (0.0-1.0)
 * @return 计算得到的颜色
 */
static uint32_t calculate_gradient(uint32_t start_color, uint32_t end_color, float progress)
{
  if (progress < 0.0f) progress = 0.0f;
  if (progress > 1.0f) progress = 1.0f;
  
  uint8_t start_green = (start_color >> 16) & 0xFF;
  uint8_t start_red = (start_color >> 8) & 0xFF;
  uint8_t start_blue = start_color & 0xFF;
  
  uint8_t end_green = (end_color >> 16) & 0xFF;
  uint8_t end_red = (end_color >> 8) & 0xFF;
  uint8_t end_blue = end_color & 0xFF;
  
  uint8_t green = (uint8_t)(start_green + (end_green - start_green) * progress);
  uint8_t red = (uint8_t)(start_red + (end_red - start_red) * progress);
  uint8_t blue = (uint8_t)(start_blue + (end_blue - start_blue) * progress);
  
  return (green << 16) | (red << 8) | blue;
}

/**
 * @brief 亮度矫正函数
 * 
 * 使用伽马矫正使亮度看起来线性增加，改善视觉效果。
 * 
 * @param brightness 原始亮度值 (0.0-1.0)
 * @return 矫正后的亮度值
 */
static float brightness_correction(float brightness)
{
  // 使用改进的亮度矫正函数，使亮度变化更平滑
  // 结合线性和伽马矫正，在低亮度区域有更细腻的变化
  if (brightness <= 0.0f) return 0.0f;
  if (brightness >= 1.0f) return 1.0f;
  
  // 使用平滑的亮度曲线，在低亮度区域更敏感
  return brightness * brightness * (3.0f - 2.0f * brightness);
}
