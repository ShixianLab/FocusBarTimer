/**
  ******************************************************************************
  * @file    battery.c
  * @brief   电池管理模块实现 (合并bsp_adc)
  * @version 1.0
  * @note    本文件实现了电池电量检测和管理功能，通过ADC读取电池电压并计算电量。
  *
  *          电压分压计算公式:
  *          硬件采用2K:1K电阻分压网络:
  *            VBAT ----[2K]----+----[1K]---- GND
  *                             |
  *                            ADC引脚
  *
  *          分压比: V_adc = VBAT * 1K / (2K + 1K) = VBAT / 3
  *          即: VBAT = V_adc * 3
  *
  *          ADC使用片内2.048V参考电压，12位分辨率(0~4095):
  *          V_adc = ADC_raw * 2.048 / 4096
  *
  *          代入得: VBAT = ADC_raw * 2.048 / 4096 * 3
  *
  *          实际使用ADC原始值直接映射电量:
  *          - 满电4.2V: V_adc = 4.2/3 = 1.4V → ADC_raw = 1.4/2.048*4096 ≈ 2800
  *          - 低压3.0V: V_adc = 3.0/3 = 1.0V → ADC_raw = 1.0/2.048*4096 ≈ 2000
  *          电量 = (ADC_raw - 2000) / (2800 - 2000)
  *
  *          ADC驱动(bsp_adc)已合并为本文件的静态函数，
  *          adc_init/adc_deinit/adc_read仅供内部使用。
  ******************************************************************************
  */
#include "battery.h"
#include "py32f0xx_hal.h"
#include "py32f002b_hal_adc.h"
#include "py32f002b_hal_rcc.h"

/* ==================== ADC私有变量(原bsp_adc) ==================== */

static ADC_HandleTypeDef hadc = {0};

/* ==================== ADC私有函数(原bsp_adc) ==================== */

static void adc_init(void)
{
  hadc.Instance = ADC1;
  hadc.Init.ClockPrescaler        = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc.Init.Resolution            = ADC_RESOLUTION_12B;
  hadc.Init.DataAlign             = ADC_DATAALIGN_RIGHT;
  hadc.Init.ScanConvMode          = ADC_SCAN_DIRECTION_FORWARD;
  hadc.Init.EOCSelection          = ADC_EOC_SINGLE_CONV;
  hadc.Init.LowPowerAutoWait      = DISABLE;
  hadc.Init.ContinuousConvMode    = DISABLE;
  hadc.Init.DiscontinuousConvMode = DISABLE;
  hadc.Init.ExternalTrigConv      = ADC_SOFTWARE_START;
  hadc.Init.ExternalTrigConvEdge  = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc.Init.Overrun               = ADC_OVR_DATA_OVERWRITTEN;
  hadc.Init.SamplingTimeCommon    = ADC_SAMPLETIME_239CYCLES_5;
  HAL_ADC_Init(&hadc);
  HAL_ADC_ConfigVrefBuf(&hadc, ADC_VREFBUF_2P048V);

  ADC_ChannelConfTypeDef sConfig = {0};
  sConfig.Rank         = ADC_RANK_CHANNEL_NUMBER;
  sConfig.Channel      = ADC_CHANNEL_0;
  HAL_ADC_ConfigChannel(&hadc, &sConfig);
  HAL_ADCEx_Calibration_Start(&hadc);
}

static void adc_deinit(void)
{
  HAL_ADC_DeInit(&hadc);
}

static uint16_t adc_read(void)
{
  uint16_t value = 0;
  if (HAL_ADC_Start(&hadc) == HAL_OK) {
    if (HAL_ADC_PollForConversion(&hadc, 1000000) == HAL_OK) {
      value = (uint16_t)HAL_ADC_GetValue(&hadc);
    }
  }
  HAL_ADC_Stop(&hadc);
  return value;
}

/* ==================== 电池电压参数宏定义 ==================== */

#define VOL_MAX_VALUE 2800    	/* ADC原始值上限: 2K:1K分压，满电4.2V分压后约1.4V，
	                                   片内2.048V参考，12位ADC，1.4/2.048*4096 ≈ 2800 */
#define VOL_MIN_VALUE 2000    	/* ADC原始值下限: 2K:1K分压，芯片低压保护3V分压后约1V，
	                                   片内2.048V参考，12位ADC，1.0/2.048*4096 ≈ 2000 */

/* ==================== 电池私有变量 ==================== */

static float battery_level = 0.0f;  /* 当前电池电量(0.0-1.0)，0.0=3V低压，1.0=4.2V满电 */

/* ==================== 电池公共函数实现 ==================== */

/**
  * @brief  初始化电池管理模块
  * @note   初始化ADC外设，并立即执行一次电量检测以获取初始电量值。
  * @param  无
  * @retval 无
  */
void battery_init(void)
{
  adc_init();

  battery_update();
}

/**
  * @brief  关闭电池管理模块
  * @note   反初始化ADC外设，停止电池电压检测
  * @param  无
  * @retval 无
  */
void battery_deinit(void){
	adc_deinit();
}


/**
  * @brief  更新电池状态
  * @note   10次ADC快速采样取平均值(无延时，总耗时<0.1ms)，
  *         替代原来10×HAL_Delay(1)=10ms阻塞方式(P5.1)。
  *         ADC转换时间约几微秒，快速连续采样仍可有效滤除噪声。
  */
void battery_update(void)
{
  uint32_t sum = 0;
  uint8_t samples = 10;

  for (uint8_t i = 0; i < samples; i++) {
    sum += adc_read();
  }

  uint16_t battery_raw_value = sum / samples;

	if(battery_raw_value > VOL_MAX_VALUE)
	{
			battery_raw_value = VOL_MAX_VALUE;
  } else if(battery_raw_value < VOL_MIN_VALUE)
	{
		battery_raw_value = VOL_MIN_VALUE;
	}
  battery_level = (float)(battery_raw_value - VOL_MIN_VALUE) / (float)(VOL_MAX_VALUE - VOL_MIN_VALUE);
}

/**
  * @brief  获取电池电量等级
  * @note   返回最近一次battery_update()计算的电池电量，范围0.0-1.0。
  *         0.0对应3.0V(低压保护)，1.0对应4.2V(满电)。
  * @param  无
  * @retval 电池电量(0.0-1.0)，0.0=3V低压，1.0=4.2V满电
  */
float battery_get_level(void)
{
  return battery_level;
}
