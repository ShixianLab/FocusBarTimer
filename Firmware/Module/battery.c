/**
  ******************************************************************************
  * @file    battery.c
  * @brief   电池管理模块实现
  * @version 1.0
  * @date    2026-03-01
  * @note    本文件实现了电池电量检测和管理功能，通过ADC读取电池电压并计算电量
  ******************************************************************************
  */
#include "battery.h"
#include "bsp_adc.h"
#include "py32f0xx_hal.h"

/* 电池电压参数宏定义 --------------------------------------------------------*/
#define VOL_MAX_VALUE 2800    	/* 2K:1K分压，满电4.2V分压后约1.4V，基准片内2.048V，对应ADC值2800*/
#define VOL_MIN_VALUE 2000    	/* 2K:1K分压，芯片低压保护3V分压后约1V，基准片内2.048V，对应ADC值2000*/

/* 私有变量 ------------------------------------------------------------------*/
static float battery_level = 0.0f;  /* 当前电池电量 */
/* 私有函数原型 --------------------------------------------------------------*/

/* 函数实现 ------------------------------------------------------------------*/
/**
  * @brief  初始化电池管理模块
  * @note   初始化ADC用于电池电压检测，并进行初始电量检查
  * @param  无
  * @retval 无
  */
void battery_init(void)
{
  // 初始化ADC
  adc_config();
  
  // 初始电池电量检查
  battery_update();
}

/**
  * @brief  Configures Battary charge status GPIO 
  * @note   配置电池充电状态引脚为输入模式，用于检测电池是否充电
  * @retval None
  */
void BSP_TP5400_Status_Init(void)
{
	__HAL_RCC_GPIOB_CLK_ENABLE();
	
  GPIO_InitTypeDef gpioinitstruct;

  gpioinitstruct.Pin = GPIO_PIN_5 | GPIO_PIN_7;
  gpioinitstruct.Pull = GPIO_NOPULL;
  gpioinitstruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
  gpioinitstruct.Mode = GPIO_MODE_INPUT;
	HAL_GPIO_Init(GPIOB, &gpioinitstruct);
}

/**
  * @brief  更新电池状态
  * @note   读取ADC值并计算电池电量等级
  * @param  无
  * @retval 无
  */
void battery_update(void)
{
  // 多次采样取平均值，提高读数稳定性
  uint32_t sum = 0;
  uint8_t samples = 10;
  
  for (uint8_t i = 0; i < samples; i++) {
    // 通过ADC读取电池电压
    uint16_t battery_raw_value = adc_read();
    sum += battery_raw_value;
    // 短暂延时，确保采样间隔
    HAL_Delay(1);
  }
  
  uint16_t battery_raw_value = sum / samples;
  
	if(battery_raw_value > VOL_MAX_VALUE)
	{
			battery_raw_value = VOL_MAX_VALUE;  /* 限制最大值，防止计算出错 */
  } else if(battery_raw_value < VOL_MIN_VALUE)
	{
		battery_raw_value = VOL_MIN_VALUE;  /* 限制最小值，防止计算出错 */
	}
	// 计算电池电量等级
  battery_level = (float)(battery_raw_value - VOL_MIN_VALUE) / (float)(VOL_MAX_VALUE - VOL_MIN_VALUE);
}

/**
  * @brief  获取电池电量等级
  * @note   返回当前电池电量等级（0-10），对应0-100%电量
  * @param  无
  * @retval 电池电量等级（0-10）
  */
float battery_get_level(void)
{
  return battery_level;
}
