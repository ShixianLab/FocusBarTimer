/**
  ******************************************************************************
  * @file    battery.h
  * @brief   电池管理模块头文件 (合并bsp_adc)
  * @version 1.0
  * @note    本文件定义了电池管理相关的函数和常量，用于检测电池电量。
  *          硬件: 2K:1K电阻分压网络，片内2.048V参考电压ADC。
  *          电压范围: 3.0V(低压保护) ~ 4.2V(满电)。
  *          电量计算: battery_level = (ADC_raw - 2000) / (2800 - 2000)
  *
  *          ADC驱动(bsp_adc)已合并到battery.c中作为静态函数，
  *          外部无需再包含bsp_adc.h。
  ******************************************************************************
  */


#ifndef BATTERY_H
#define BATTERY_H

/* Includes ------------------------------------------------------------------*/
#include <stdint.h>

/* Exported types ------------------------------------------------------------*/

/* Exported constants --------------------------------------------------------*/

/* Exported macro ------------------------------------------------------------*/

/* Exported functions prototypes ---------------------------------------------*/
/**
  * @brief  初始化电池管理模块
  * @note   初始化ADC外设(片内2.048V参考)，并立即执行一次电量检测
  * @param  无
  * @retval 无
  */
void battery_init(void);

/**
  * @brief  关闭电池管理模块
  * @note   反初始化ADC外设
  * @param  无
  * @retval 无
  */
void battery_deinit(void);

/**
  * @brief  更新电池状态
  * @note   10次ADC采样取平均，线性映射到0.0-1.0电量范围。
  *         电压分压计算: V_adc = VBAT / 3 (2K:1K分压)
  *         电量公式: battery_level = (ADC_raw - 2000) / (2800 - 2000)
  *         对应: 3.0V(0%) ~ 4.2V(100%)
  * @param  无
  * @retval 无
  */
void battery_update(void);

/**
  * @brief  获取电池电量等级
  * @note   返回最近一次battery_update()计算的电量值
  * @param  无
  * @retval 电池电量(0.0-1.0)，0.0=3V低压，1.0=4.2V满电
  */
float battery_get_level(void);

#endif /* BATTERY_H */
