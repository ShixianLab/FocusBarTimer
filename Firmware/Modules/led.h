/**
  ******************************************************************************
  * @file    led.h
  * @brief   LED控制系统头文件 (合并bsp_spi)
  * @note    10颗WS2812 RGB LED，通过SPI(MOSI)驱动。
  *          WS2812 SPI编码(3MHz, 4bit/WS2812 bit): 0b1000='0'(高333ns), 0b1110='1'(高1000ns)。
  *          颜色格式: GRB (0x00GGRRBB)。
  *          亮度使用uint8_t(0~255)，0=全灭，255=全亮。
  *
  *          SPI驱动(bsp_spi)已合并到led.c中作为静态函数，
  *          外部无需再包含bsp_spi.h。
  ******************************************************************************
  */

#ifndef LED_H
#define LED_H

#include <stdint.h>

#define NUM_LEDS 10                /**< LED灯带数量(WS2812级联10颗) */

/* ==================== LED颜色配置(GRB格式) ==================== */
/* 格式: 0xGGRRBB，即高字节=绿，中字节=红，低字节=蓝 */

#define LED_COLOR_OFF        0x000000
#define LED_COLOR_RED        0x00FF00
#define LED_COLOR_GREEN      0xFF0000
#define LED_COLOR_BLUE       0x0000FF
#define LED_COLOR_YELLOW     0xFFFF00
#define LED_COLOR_CYAN       0xFF00FF
#define LED_COLOR_WHITE      0xFFFFFF
#define LED_COLOR_ORANGE     0xFF8000
#define LED_COLOR_MAGENTA    0x00FFFF
#define LED_COLOR_PINK       0x00FF80
#define LED_COLOR_DEEP_BLUE  0x000080
#define LED_COLOR_VIOLET     0x4080FF
#define LED_COLOR_LIME       0x80FF00
#define LED_COLOR_CORAL      0x40FF20
#define LED_COLOR_TEAL       0x800080
#define LED_COLOR_GOLD       0xC0FF00
#define LED_COLOR_ROSE       0x00FF40
#define LED_COLOR_INDIGO     0x0040FF

/* ==================== 电池闪烁指示配置 ==================== */

#define BLINKING_BATTERY_LOW_COLOR   LED_COLOR_RED     /**< 低电量闪烁色 */
#define BLINKING_BATTERY_HIGH_COLOR  LED_COLOR_GREEN   /**< 高电量闪烁色 */
#define BLINKING_INTERVAL_MS         500               /**< 闪烁间隔(ms) */

/* ==================== LED效果类型枚举 ==================== */

/**
 * @brief LED进度条显示效果风格
 * @note  LED_EFFECT_PROGRESS_BAR: 进度条逐颗点亮
 *        LED_EFFECT_METEOR: 流星拖尾流动点亮
 */
typedef enum {
    LED_EFFECT_PROGRESS_BAR,  /**< 进度条效果 */
    LED_EFFECT_METEOR         /**< 流星效果 */
} led_effect_type_t;

/* ==================== LED控制接口 ==================== */

/** 初始化LED控制系统(SPI 2.4MHz + 清除所有LED) */
void led_init(void);

/** 反初始化SPI外设，停止LED通信 */
void led_deinit(void);

/** 设置所有LED为相同颜色(GRB格式) */
void led_set_color(uint32_t color);

/** 设置单个LED颜色，索引0~9 */
void led_set_led_color(uint8_t led_index, uint32_t color);

/** 设置所有LED亮度(0~255)，超范围钳位 */
void led_set_intensity(uint8_t intensity);

/** 设置单个LED亮度(0~255)，索引0~9，超范围钳位 */
void led_set_led_intensity(uint8_t led_index, uint8_t intensity);

/** 清除所有LED(颜色=OFF，亮度=0)，需led_update()才生效 */
void led_clear_all(void);

/** 将缓冲区数据发送到WS2812硬件，刷新所有LED显示 */
void led_update(void);

/* ==================== LED特效接口 ==================== */

/** 呼吸灯效果：亮度在最低~最大间渐变，需固定频率调用 */
void led_do_breathing(uint32_t color);

/** 脉冲效果：亮度按正弦波变化(查表法)，需固定频率调用 */
void led_do_pulsing(uint32_t color);

/** 进度条效果：按进度点亮LED，支持前进/倒退方向 */
void led_do_progress_bar(float progress, uint32_t color_low, uint32_t color_high, uint8_t direction);

/** 流星效果：带拖尾来回流动，颜色由进度决定 */
void led_do_meteor(float progress, uint32_t color_low, uint32_t color_high, uint8_t direction);

/** 闪烁效果：已点亮LED在亮/暗间切换，频率由BLINKING_INTERVAL_MS决定 */
void led_do_blinking(uint32_t current_time, float progress, uint32_t color_low, uint32_t color_high);

#endif /* LED_H */
