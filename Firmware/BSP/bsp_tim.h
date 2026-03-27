/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    bsp_tim.h
  * @brief   TIM外设驱动头文件，用于PWM输出控制
  * @version 1.0
  * @date    2026-03-01
  * @note    本文件定义了TIM定时器的PWM相关函数，用于控制WS2812 LED等设备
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

#ifndef BSP_TIM_H
#define BSP_TIM_H

#include <stdint.h>
#include "py32f002b_hal_tim.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
  * @brief  初始化TIM为PWM模式
  * @note   配置TIM定时器为PWM输出模式，用于WS2812 LED控制
  * @param  tim: TIM外设指针（如TIM1）
  * @param  channel: TIM通道（如TIM_CHANNEL_1）
  * @param  frequency: PWM频率（Hz）
  * @param  duty_cycle: PWM占空比 (0-100)
  * @retval 无
  */
void tim_pwm_config(TIM_TypeDef* tim, uint32_t channel, uint32_t frequency, uint32_t duty_cycle);

/**
  * @brief  启动PWM输出
  * @note   启动指定TIM通道的PWM输出
  * @param  tim: TIM外设指针（如TIM1）
  * @param  channel: TIM通道（如TIM_CHANNEL_1）
  * @retval 无
  */
void tim_pwm_start(TIM_TypeDef* tim, uint32_t channel);

/**
  * @brief  停止PWM输出
  * @note   停止指定TIM通道的PWM输出
  * @param  tim: TIM外设指针（如TIM1）
  * @param  channel: TIM通道（如TIM_CHANNEL_1）
  * @retval 无
  */
void tim_pwm_stop(TIM_TypeDef* tim, uint32_t channel);

/**
  * @brief  设置PWM频率
  * @note   修改指定TIM通道的PWM频率
  * @param  tim: TIM外设指针（如TIM1）
  * @param  channel: TIM通道（如TIM_CHANNEL_1）
  * @param  frequency: PWM频率（Hz）
  * @retval 无
  */
void tim_pwm_set_frequency(TIM_TypeDef* tim, uint32_t channel, uint32_t frequency);

#ifdef __cplusplus
}
#endif

#endif // BSP_TIM_H
