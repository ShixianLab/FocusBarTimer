/**
  ******************************************************************************
  * @file    bsp_adc.c
  * @brief   ADC外设驱动实现，用于电池电压检测
  * @version 1.0
  * @date    2026-03-01
  * @note    本文件实现了ADC的初始化和读取功能，使用ADC通道0进行电池电压检测
  ******************************************************************************
  */

#include "bsp_adc.h"
#include "py32f002b_hal_adc.h"
#include "py32f002b_hal_rcc.h"

/* 私有变量 ------------------------------------------------------------------*/
static ADC_HandleTypeDef hadc = {0};          /* ADC句柄 */
volatile uint16_t aADCxConvertedData;         /* ADC转换结果 */

/* 函数实现 ------------------------------------------------------------------*/
/**
  * @brief  初始化ADC外设
  * @note   配置ADC1为12位分辨率，使用通道0进行电池电压检测
  * @param  无
  * @retval 无
  */
void adc_config(void)
{
  hadc.Instance = ADC1;                                                      /* 使用ADC1 */
  
  hadc.Init.ClockPrescaler        = ADC_CLOCK_SYNC_PCLK_DIV4;                /* ADC时钟为PCLK/4 */
  hadc.Init.Resolution            = ADC_RESOLUTION_12B;                      /* 12位分辨率 */
  hadc.Init.DataAlign             = ADC_DATAALIGN_RIGHT;                     /* 数据右对齐 */
  hadc.Init.ScanConvMode          = ADC_SCAN_DIRECTION_FORWARD;              /* 扫描方向：正向 */
  hadc.Init.EOCSelection          = ADC_EOC_SINGLE_CONV;                     /* 单次转换结束 */
  hadc.Init.LowPowerAutoWait      = DISABLE;                                 /* 禁用低功耗自动等待 */
  hadc.Init.ContinuousConvMode    = DISABLE;                                 /* 禁用连续转换模式 */
  hadc.Init.DiscontinuousConvMode = DISABLE;                                 /* 禁用不连续转换模式 */
  hadc.Init.ExternalTrigConv      = ADC_SOFTWARE_START;                      /* 软件触发 */
  hadc.Init.ExternalTrigConvEdge  = ADC_EXTERNALTRIGCONVEDGE_NONE;           /* 无外部触发边缘 */
  hadc.Init.Overrun               = ADC_OVR_DATA_OVERWRITTEN;                /* 数据覆盖模式 */
  hadc.Init.SamplingTimeCommon    = ADC_SAMPLETIME_239CYCLES_5;              /* 采样时间：239.5个ADC时钟周期 */
  if (HAL_ADC_Init(&hadc) != HAL_OK)                                         /* ADC初始化 */
  {
		// 失败处理
  }
	
	// 选择 2.048V 片内电压作为参考电压
	if (HAL_ADC_ConfigVrefBuf(&hadc, ADC_VREFBUF_2P048V) != HAL_OK)
	{
		// 失败处理
	}
	
	// 配置ADC通道
  ADC_ChannelConfTypeDef sConfig = {0};
  sConfig.Rank         = ADC_RANK_CHANNEL_NUMBER;                            /* 通道排名 */
  sConfig.Channel      = ADC_CHANNEL_0;                                      /* 使用通道0 */
  if (HAL_ADC_ConfigChannel(&hadc, &sConfig) != HAL_OK)                       /* 配置ADC通道 */
  {
		// 失败处理
  }
    
  if (HAL_ADCEx_Calibration_Start(&hadc) != HAL_OK)                           /* ADC校准 */
  {
		// 失败处理
  }
  
}

/**
  * @brief  读取ADC通道值
  * @note   启动ADC转换并读取结果，用于电池电压检测
  * @param  无
  * @retval ADC值 (0-4095)，对应0-3.3V电压
  */
uint16_t adc_read(void)
{
  uint16_t value = 0;
  
  // 开始ADC转换
  if (HAL_ADC_Start(&hadc) == HAL_OK) {
    // 等待转换完成
    if (HAL_ADC_PollForConversion(&hadc, 1000000) == HAL_OK) {
      // 读取ADC值
      value = (uint16_t)HAL_ADC_GetValue(&hadc);
    }
  }
  
  // 停止ADC转换
  HAL_ADC_Stop(&hadc);
  
  return value;
}

