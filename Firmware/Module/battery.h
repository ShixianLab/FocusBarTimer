/**
  ******************************************************************************
  * @file    battery.h
  * @brief   电池管理模块头文件
  * @version 1.0
  * @date    2026-02-28
  * @note    本文件定义了电池管理相关的函数和常量，用于检测电池电量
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
  * @note   初始化ADC用于电池电压检测
  * @param  无
  * @retval 无
  */
void battery_init(void);

/**
  * @brief  更新电池状态
  * @note   读取ADC值并计算电池电量
  * @param  无
  * @retval 无
  */
void battery_update(void);

/**
  * @brief  获取电池电量等级
  * @note   返回当前电池电量等级（0-10）
  * @param  无
  * @retval 电池电量，对应0-100%电量
  */
float battery_get_level(void);

#endif /* BATTERY_H */