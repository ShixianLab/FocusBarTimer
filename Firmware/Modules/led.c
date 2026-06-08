/**
  ******************************************************************************
  * @file    led.c
  * @brief   LED控制系统实现 (合并bsp_spi)
  * @note    采用数据驱动方式，支持非阻塞的LED效果管理。
  *          硬件平台: PY32F002B (Cortex-M0+)
  *          10颗WS2812 RGB LED，通过SPI(MOSI)驱动。
  *
  *          WS2812 SPI编码方式:
 *          SPI时钟频率3MHz(24MHz PCLK /8)，4 SPI bits编码1 WS2812 bit:
 *          - 编码'0'位: SPI发送0b1000，高电平1/4=333ns (规范:250~550ns)
 *          - 编码'1'位: SPI发送0b1110，高电平3/4=1000ns (规范:650~1000ns)
 *          每SPI字节(8bit)承载2个WS2812 bit，每颗LED需12字节。
 *          数据帧结束后需>50us低电平复位(以NOP延时实现)。
  *
  *          亮度使用uint8_t(0~255)替代float，消除热路径软浮点运算。
  *          adjust_intensity/brightness_correction均为纯整数运算。
  *
  *          SPI驱动(bsp_spi)已合并为本文件的静态函数，
  *          spi_init/spi_deinit/spi_transmit仅供内部使用。
  ******************************************************************************
  */

#include "led.h"
#include "py32f0xx_hal.h"
#include "py32f002b_hal_spi.h"

/* ==================== SPI私有变量(原bsp_spi) ==================== */

static SPI_HandleTypeDef hspi1 = {0};

/* ==================== SPI私有函数(原bsp_spi) ==================== */

static void spi_init(void)
{
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_8;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  HAL_SPI_Init(&hspi1);
}

static void spi_deinit(void)
{
  HAL_SPI_DeInit(&hspi1);
}

static void spi_transmit(uint8_t* data, uint32_t size)
{
  HAL_SPI_Transmit(&hspi1, data, size, 100);
}

/* ==================== 私有常量 ==================== */

/* 呼吸灯配置 (uint8_t亮度: 0=全灭, 255=全亮) */
#define BREATHING_DEFAULT_BRIGHTNESS   26    /**< ≈0.1×255，最低亮度 */
#define BREATHING_MAX_BRIGHTNESS       255   /**< 最大亮度 */
#define BREATHING_BRIGHTNESS_STEP      3     /**< ≈0.01×255，每次增减量 */

/* 脉冲效果配置 */
#define PULSING_STEP_INCREMENT         1     /**< 步长增量 */

/* 流星效果配置 */
#define METEOR_TRAIL_LENGTH            3     /**< 拖尾长度(含头部共3颗LED) */

/* 正弦查表法 —— 替代浮点sin()，节省~1-3KB Flash(libm软浮点库)
 * 利用sin(x)对称性: 只存储0~π/2的16个采样点(8bit精度)，
 * 通过象限映射覆盖完整周期，约63步完成一个周期。
 *
 * 输出为正弦波包络(0~255)，第1象限递增，第2象限递减，
 * 第3象限递增，第4象限递减，形成连续的脉冲效果。
 */
static const uint8_t sin_quarter[16] = {
    0,  25,  50,  74,  98, 120, 142, 162,
  180, 197, 212, 225, 236, 244, 250, 254
};

/**
 * @brief  正弦查表函数(8bit精度，纯整数运算)
 * @param  step 正弦波步进值，映射到0~2π周期(约63步/周期)
 * @retval 正弦包络值，范围0~255
 */
static uint8_t sin_lookup(uint32_t step)
{
  uint32_t pos = step % 63;
  uint8_t  idx, val;

  if (pos < 16) {                   /* 第1象限: 直接查表 */
    return sin_quarter[pos];
  } else if (pos < 32) {            /* 第2象限: 镜像查表 */
    idx = 31 - pos;
    val = sin_quarter[idx];
    return 255 - val;
  } else if (pos < 47) {            /* 第3象限: 镜像+取补 */
    idx = pos - 32;
    val = sin_quarter[idx];
    return 255 - val;
  } else {                          /* 第4象限 */
    idx = 62 - pos;
    return sin_quarter[idx];
  }
}

/* ==================== 进度条/闪烁公共信息(P3.6) ==================== */

/**
 * @brief 进度条/闪烁效果的公共计算结果
 * @note  提取led_do_progress_bar和led_do_blinking的重复计算逻辑
 */
typedef struct {
    uint32_t color;              /**< 渐变颜色(GRB格式) */
    uint8_t  lit_leds;           /**< 全亮LED数量 */
    uint8_t  partial_brightness; /**< 部分点亮LED的亮度(0~255) */
} progress_info_t;

/* ==================== LED信息结构体 ==================== */

/**
 * @brief 单颗LED的状态(颜色+亮度)
 * @note  intensity使用uint8_t(0~255)替代float，节省RAM和Flash
 */
typedef struct {
  uint32_t color;       /**< GRB颜色值，格式0x00GGRRBB */
  uint8_t  intensity;   /**< 亮度值，0=全灭，255=全亮 */
} led_info_t;

/* ==================== 私有变量 ==================== */

/** LED缓冲区，索引0=灯带末端(首个WS2812数据)，索引9=灯带首端 */
static led_info_t leds[NUM_LEDS];

/** ISR延迟清除标志: ISR中调led_clear_all()时设为1，由led_update()统一处理 */
static uint8_t pending_led_clear = 0;

/* ==================== 私有函数原型 ==================== */

static void ws2812_send_byte(uint8_t byte);
static void ws2812_write_leds(const uint32_t *leds, uint8_t count);
static uint32_t adjust_intensity(uint32_t color, uint8_t intensity);
static uint32_t calculate_gradient(uint32_t start_color, uint32_t end_color, float progress);
static uint8_t  brightness_correction(uint8_t brightness);
static progress_info_t calc_progress_info(float progress, uint32_t color_low,
                                           uint32_t color_high, uint8_t direction);

/* ==================== 公共函数实现 ==================== */

/**
  * @brief  初始化LED控制系统
  * @note   初始化SPI1(2.4MHz主模式)用于WS2812通信，清除所有LED
  * @retval 无
  */
void led_init(void)
{
  spi_init();
  led_clear_all();
}

/**
  * @brief  反初始化LED控制系统
  * @note   关闭SPI1外设，用于低功耗模式
  * @retval 无
  */
void led_deinit(void)
{
  spi_deinit();
}

/**
  * @brief  设置所有LED为相同颜色
  * @param  color GRB格式颜色值(0x00GGRRBB)
  * @retval 无
  */
void led_set_color(uint32_t color)
{
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    leds[i].color = color;
  }
}

/**
  * @brief  设置单颗LED颜色
  * @param  led_index LED索引(0~9)，越界则忽略
  * @param  color     GRB格式颜色值(0x00GGRRBB)
  * @retval 无
  */
void led_set_led_color(uint8_t led_index, uint32_t color)
{
  if (led_index < NUM_LEDS) {
    leds[led_index].color = color;
  }
}

/**
  * @brief  设置所有LED亮度
  * @param  intensity 亮度值(0=全灭, 255=全亮)
  * @retval 无
  */
void led_set_intensity(uint8_t intensity)
{
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    leds[i].intensity = intensity;
  }
}

/**
  * @brief  设置单颗LED亮度
  * @param  led_index LED索引(0~9)，越界则忽略
  * @param  intensity 亮度值(0=全灭, 255=全亮)
  * @retval 无
  */
void led_set_led_intensity(uint8_t led_index, uint8_t intensity)
{
  if (led_index < NUM_LEDS) {
    leds[led_index].intensity = intensity;
  }
}

/**
  * @brief  清除所有LED(关闭显示)
  * @note   将所有LED颜色设为OFF、亮度设为0。需led_update()后才生效。
  * @retval 无
  */
void led_clear_all(void)
{
  if (__get_IPSR() != 0) {
    /* ISR上下文: 延迟到主循环led_update()中执行清除，
     * 避免与效果函数竞争写入leds[]缓冲区导致闪烁 */
    pending_led_clear = 1;
    return;
  }
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    leds[i].color = LED_COLOR_OFF;
    leds[i].intensity = 0;
  }
}

/**
  * @brief  刷新LED显示(发送缓冲区到WS2812硬件)
 * @note   读取leds缓冲区，对每颗LED执行亮度调节(adjust_intensity)，
 *         然后通过SPI发送GRB数据到WS2812灯带。
 *         每次主循环调用一次即可。
 * @retval 无
  */
void led_update(void)
{
  /* 处理ISR中设置的延迟清除标志: 在发送LED数据前统一清空缓冲区 */
  if (pending_led_clear) {
    for (uint8_t i = 0; i < NUM_LEDS; i++) {
      leds[i].color = LED_COLOR_OFF;
      leds[i].intensity = 0;
    }
    pending_led_clear = 0;
  }

  uint32_t adjusted_leds[NUM_LEDS];

  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    adjusted_leds[i] = adjust_intensity(leds[i].color, leds[i].intensity);
  }

  ws2812_write_leds(adjusted_leds, NUM_LEDS);
}

/* ==================== LED特效实现 ==================== */

/**
 * @brief 呼吸灯效果
 * @note  亮度在BREATHING_DEFAULT_BRIGHTNESS(26)和255之间线性渐变，
 *        每次调用增减BREATHING_BRIGHTNESS_STEP(3)。
 */
void led_do_breathing(uint32_t color)
{
  static uint8_t breathing_brightness = BREATHING_DEFAULT_BRIGHTNESS;
  static int8_t breathing_direction = 1;

  /* 更新亮度 */
  if (breathing_direction > 0) {
    breathing_brightness += BREATHING_BRIGHTNESS_STEP;
    if (breathing_brightness >= BREATHING_MAX_BRIGHTNESS ||
        breathing_brightness < BREATHING_DEFAULT_BRIGHTNESS) {  /* 溢出保护 */
      breathing_brightness = BREATHING_MAX_BRIGHTNESS;
      breathing_direction = -1;
    }
  } else {
    if (breathing_brightness > BREATHING_BRIGHTNESS_STEP) {
      breathing_brightness -= BREATHING_BRIGHTNESS_STEP;
    }
    if (breathing_brightness <= BREATHING_DEFAULT_BRIGHTNESS) {
      breathing_brightness = BREATHING_DEFAULT_BRIGHTNESS;
      breathing_direction = 1;
    }
  }

  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    leds[i].color = color;
    leds[i].intensity = breathing_brightness;
  }
}

/**
 * @brief 脉冲效果(查表法)
 * @note  亮度按正弦包络变化(0~255)，每次调用递增步长1。
 *        约63步完成一个周期(正弦波4个象限)。
 */
void led_do_pulsing(uint32_t color)
{
  static uint32_t pulsing_step = 0;

  /* 直接使用查表结果，无需浮点除法 */
  uint8_t intensity = sin_lookup(pulsing_step);

  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    leds[i].color = color;
    leds[i].intensity = intensity;
  }

  pulsing_step += PULSING_STEP_INCREMENT;
}

/**
 * @brief 进度条效果
 * @note  使用calc_progress_info()计算公共信息，减少重复代码(P3.6)。
 *        direction=1: 从索引0开始点亮(前进)
 *        direction=0: 从索引9开始点亮(倒退)
 */
void led_do_progress_bar(float progress, uint32_t color_low, uint32_t color_high, uint8_t direction)
{
  progress_info_t info = calc_progress_info(progress, color_low, color_high, direction);

  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    uint8_t led_index = direction ? i : (NUM_LEDS - 1 - i);

    if (i < info.lit_leds) {
      leds[led_index].color = info.color;
      leds[led_index].intensity = 255;
    } else if (i == info.lit_leds && info.partial_brightness > 0) {
      leds[led_index].color = info.color;
      leds[led_index].intensity = brightness_correction(info.partial_brightness);
    } else {
      leds[led_index].color = LED_COLOR_OFF;
      leds[led_index].intensity = 0;
    }
  }
}

/**
 * @brief 流星效果
 * @note  流星在灯带上来回移动(含3颗LED拖尾)，
 *        拖尾亮度使用平方衰减。颜色由进度值渐变。
 */
void led_do_meteor(float progress, uint32_t color_low, uint32_t color_high, uint8_t direction)
{
  if (progress < 0.0f) progress = 0.0f;
  if (progress > 1.0f) progress = 1.0f;

  static float meteor_position = 0.0f;
  static int8_t meteor_direction = 1;

  const float METEOR_SPEED = 0.2f;

  meteor_position += meteor_direction * METEOR_SPEED;

  if (meteor_position >= (NUM_LEDS + METEOR_TRAIL_LENGTH)) {
    meteor_position = (NUM_LEDS + METEOR_TRAIL_LENGTH) - 0.1f;
    meteor_direction = -1;
  } else if (meteor_position <= 0.0f) {
    meteor_position = 0.0f;
    meteor_direction = 1;
  }

  /* 颜色始终从 color_low 渐变到 color_high，与进度条保持一致 */
  uint32_t color = calculate_gradient(color_low, color_high, progress);

  int pos = (int)meteor_position;

  /* 清除所有LED */
  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    leds[i].color = LED_COLOR_OFF;
    leds[i].intensity = 0;
  }

  /* 绘制流星和拖尾 */
  for (int i = 0; i < METEOR_TRAIL_LENGTH; i++) {
    int led_pos;
    float trail_progress;

    if (direction) {
      led_pos = NUM_LEDS - 1 - pos + i;
      trail_progress = 1.0f - (i + (meteor_position - pos)) / METEOR_TRAIL_LENGTH;
    } else {
      led_pos = pos - i;
      trail_progress = (i + (meteor_position - pos)) / METEOR_TRAIL_LENGTH;
    }

    if (led_pos >= 0 && led_pos < NUM_LEDS) {
      /* 平方衰减 + 转uint8_t: trail_progress范围0~1，×255得0~255 */
      uint8_t brightness = (uint8_t)(trail_progress * trail_progress * 255.0f);
      leds[led_pos].color = color;
      leds[led_pos].intensity = brightness;
    }
  }
}

/**
 * @brief 闪烁效果
 * @note  使用calc_progress_info()计算公共信息(P3.6)。
 *        已点亮LED在255和0之间切换，频率由BLINKING_INTERVAL_MS决定。
 */
void led_do_blinking(uint32_t current_time, float progress, uint32_t color_low, uint32_t color_high)
{
  static uint32_t last_time = 0;
  static uint8_t blink_state = 0;

  if (current_time - last_time >= BLINKING_INTERVAL_MS) {
    blink_state = !blink_state;
    last_time = current_time;
  }

  /* blinking只有前进方向 */
  progress_info_t info = calc_progress_info(progress, color_low, color_high, 1);

  for (uint8_t i = 0; i < NUM_LEDS; i++) {
    if (i < info.lit_leds) {
      leds[i].color = info.color;
      leds[i].intensity = blink_state ? 255 : 0;
    } else if (i == info.lit_leds && info.partial_brightness > 0) {
      leds[i].color = info.color;
      leds[i].intensity = blink_state ? brightness_correction(info.partial_brightness) : 0;
    } else {
      leds[i].color = LED_COLOR_OFF;
      leds[i].intensity = 0;
    }
  }
}

/* ==================== 私有函数实现 ==================== */

/**
  * @brief  WS2812数据帧发送
  * @note   采用4 SPI bits/WS2812 bit编码(3MHz SPI):
  *         '0'→0b1000(T0H≈333ns), '1'→0b1110(T1H≈1000ns)，均符合WS2812规格。
  *         每SPI字节承载2个WS2812 bit，每LED需12字节。
  *         逆序发送(count-1→0)，GRB顺序。
  *         关中断发送以确保WS2812时序不受SysTick干扰，
  *         总传输时间约320us(远小于SysTick周期1ms)，安全无tick丢失。
  *         帧后以NOP延时~50us替代HAL_Delay(1)，避免阻塞1ms。
  */
static void ws2812_write_leds(const uint32_t *leds, uint8_t count)
{
  static const uint8_t ws2812_encode[4] = {
    0x88,  /* 00 → 1000 1000 */
    0x8E,  /* 01 → 1000 1110 */
    0xE8,  /* 10 → 1110 1000 */
    0xEE,  /* 11 → 1110 1110 */
  };

  uint8_t spi_data[NUM_LEDS * 12];
  uint16_t spi_len = 0;

  for (int8_t i = count - 1; i >= 0; i--) {
    uint32_t color = leds[i];
    uint8_t green = (color >> 16) & 0xFF;
    uint8_t red   = (color >> 8) & 0xFF;
    uint8_t blue  = color & 0xFF;

    spi_data[spi_len++] = ws2812_encode[green >> 6];
    spi_data[spi_len++] = ws2812_encode[(green >> 4) & 3];
    spi_data[spi_len++] = ws2812_encode[(green >> 2) & 3];
    spi_data[spi_len++] = ws2812_encode[green & 3];

    spi_data[spi_len++] = ws2812_encode[red >> 6];
    spi_data[spi_len++] = ws2812_encode[(red >> 4) & 3];
    spi_data[spi_len++] = ws2812_encode[(red >> 2) & 3];
    spi_data[spi_len++] = ws2812_encode[red & 3];

    spi_data[spi_len++] = ws2812_encode[blue >> 6];
    spi_data[spi_len++] = ws2812_encode[(blue >> 4) & 3];
    spi_data[spi_len++] = ws2812_encode[(blue >> 2) & 3];
    spi_data[spi_len++] = ws2812_encode[blue & 3];
  }

  __disable_irq();
  spi_transmit(spi_data, spi_len);
  for (volatile uint32_t d = 0; d < 1500; d++) { __NOP(); }
  __enable_irq();
}

/**
 * @brief  颜色亮度调节(纯整数运算)
 * @note   各通道 = 原值 × intensity / 255，避免浮点乘法
 * @param  color GRB格式颜色
 * @param  intensity 亮度(0~255)
 * @retval 调整后的GRB颜色
 */
static uint32_t adjust_intensity(uint32_t color, uint8_t intensity)
{
  uint8_t red   = (uint8_t)((uint16_t)((color >> 8) & 0xFF) * intensity / 255);
  uint8_t green = (uint8_t)((uint16_t)((color >> 16) & 0xFF) * intensity / 255);
  uint8_t blue  = (uint8_t)((uint16_t)(color & 0xFF) * intensity / 255);

  return (green << 16) | (red << 8) | blue;
}

/**
 * @brief  渐变色计算(保留float进度，整数通道插值)
 * @note   线性插值: result = start + (end - start) × progress
 */
static uint32_t calculate_gradient(uint32_t start_color, uint32_t end_color, float progress)
{
  if (progress < 0.0f) progress = 0.0f;
  if (progress > 1.0f) progress = 1.0f;

  uint8_t sg = (start_color >> 16) & 0xFF;
  uint8_t sr = (start_color >> 8) & 0xFF;
  uint8_t sb = start_color & 0xFF;

  uint8_t eg = (end_color >> 16) & 0xFF;
  uint8_t er = (end_color >> 8) & 0xFF;
  uint8_t eb = end_color & 0xFF;

  uint8_t green = (uint8_t)(sg + (eg - sg) * progress);
  uint8_t red   = (uint8_t)(sr + (er - sr) * progress);
  uint8_t blue  = (uint8_t)(sb + (eb - sb) * progress);

  return (green << 16) | (red << 8) | blue;
}

/**
 * @brief  亮度矫正(Smoothstep，纯整数运算)
 * @note   公式: x² × (3×255 - 2×x) / 255²
 *         Hermite插值，低亮度区域变化更细腻(P5.2: 整数化)
 * @param  brightness 原始亮度(0~255)
 * @retval 矫正后亮度(0~255)
 */
static uint8_t brightness_correction(uint8_t brightness)
{
  if (brightness == 0)   return 0;
  if (brightness >= 255) return 255;

  uint32_t x  = brightness;
  uint32_t x2 = x * x;
  return (uint8_t)(x2 * (765U - 2U * x) / 65025U);
}

/**
 * @brief  计算进度条/闪烁效果的公共信息(P3.6)
 * @note   合并led_do_progress_bar和led_do_blinking中的重复计算:
 *         - 进度钳位
 *         - 颜色渐变(含方向)
 *         - 全亮LED数 + 部分亮度
 * @param  progress  进度值(0.0~1.0)
 * @param  color_low 进度最小值对应的颜色
 * @param  color_high 进度最大值对应的颜色
 * @param  direction 方向: 1=前进(low→high), 0=倒退(high→low)
 * @retval progress_info_t 计算结果
 */
static progress_info_t calc_progress_info(float progress, uint32_t color_low,
                                           uint32_t color_high, uint8_t direction)
{
  progress_info_t info;

  if (progress < 0.0f) progress = 0.0f;
  if (progress > 1.0f) progress = 1.0f;

  float led_progress;
  if (direction) {
    info.color = calculate_gradient(color_low, color_high, progress);
    led_progress = progress * NUM_LEDS;
  } else {
    info.color = calculate_gradient(color_high, color_low, progress);
    led_progress = (1.0f - progress) * NUM_LEDS;
  }

  info.lit_leds = (uint8_t)led_progress;
  /* 部分亮度: 小数部分 × 255，映射到0~255 */
  info.partial_brightness = (uint8_t)((led_progress - info.lit_leds) * 255.0f);

  return info;
}
