/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    bsp_adc.h
  * @brief   ADC外设驱动头文件，用于电池电压检测等功能
  * @version 1.0
  * @date    2026-03-01
  * @note    本文件定义了ADC的初始化和读取函数
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 Puya Semiconductor Co.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

#ifndef BSP_ADC_H
#define BSP_ADC_H

#include <stdint.h>

/**
  * @brief  初始化ADC外设
  * @note   使能ADC时钟并配置ADC模块，用于电池电压检测
  * @param  无
  * @retval 无
  */
void adc_config(void);

/**
  * @brief  读取ADC通道值
  * @note   读取ADC转换结果，用于电池电压检测
  * @param  无
  * @retval ADC值 (0-4095)，对应0-3.3V电压
  */
uint16_t adc_read(void);

#endif // BSP_ADC_H
