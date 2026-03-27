/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    bsp_tim.c
  * @brief   TIM外设驱动实现，用于PWM输出控制
  * @version 1.0
  * @date    2026-03-01
  * @note    本文件实现了TIM定时器的PWM功能，用于控制WS2812 LED和蜂鸣器等设备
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

#include "bsp_tim.h"
#include "py32f002b_hal_rcc.h"

/* 私有变量 ------------------------------------------------------------------*/
static TIM_HandleTypeDef htim1 = {0};          /* TIM1句柄 */

/**
  * @brief  初始化TIM为PWM模式
  * @note   配置TIM定时器为PWM输出模式，用于WS2812 LED控制
  * @param  tim: TIM外设指针（如TIM1）
  * @param  channel: TIM通道（如TIM_CHANNEL_1）
  * @param  frequency: PWM频率（Hz）
  * @param  duty_cycle: PWM占空比 (0-100)
  * @retval 无
  */
void tim_pwm_config(TIM_TypeDef* tim, uint32_t channel, uint32_t frequency, uint32_t duty_cycle)
{
  // 计算周期和脉冲宽度
  uint32_t timer_clock = HAL_RCC_GetPCLK1Freq(); // TIM1挂载在APB1总线上
  uint32_t period = (timer_clock / frequency) - 1;      /* 计算定时器周期 */
  uint32_t pulse = (period * duty_cycle) / 100;         /* 计算脉冲宽度 */

  // 初始化TIM为PWM模式
  if (tim == TIM1)
  {
    htim1.Instance = TIM1;
    htim1.Init.Prescaler = 0;                           /* 预分频器为0 */
    htim1.Init.CounterMode = TIM_COUNTERMODE_UP;        /* 向上计数模式 */
    htim1.Init.Period = period;                         /* 定时器周期 */
    htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;  /* 时钟分频 */
    htim1.Init.RepetitionCounter = 0;                  /* 重复计数器 */
    htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE; /* 禁用自动重载预加载 */
    
    if (HAL_TIM_PWM_Init(&htim1) != HAL_OK)
    {
      // 初始化失败
		//APP_ErrorHandler();
    }

    // 配置指定通道的PWM模式
    TIM_OC_InitTypeDef sConfigOC = {0};
    sConfigOC.OCMode = TIM_OCMODE_PWM1;                 /* PWM模式1 */
    sConfigOC.Pulse = pulse;                            /* 脉冲宽度 */
    sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;         /* 输出极性高 */
    sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;          /* 禁用快速模式 */
    
    if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, channel) != HAL_OK)
    {
      // 通道配置失败
		// APP_ErrorHandler();
    }

    // 不在这里启动TIM，由piezo_play_tone函数启动
  }
}

/**
  * @brief  启动PWM输出
  * @note   启动指定TIM通道的PWM输出
  * @param  tim: TIM外设指针（如TIM1）
  * @param  channel: TIM通道（如TIM_CHANNEL_1）
  * @retval 无
  */
void tim_pwm_start(TIM_TypeDef* tim, uint32_t channel)
{
  if (tim == TIM1)
  {
    HAL_TIM_PWM_Start(&htim1, channel);  /* 启动PWM输出 */
  }
}

/**
  * @brief  停止PWM输出
  * @note   停止指定TIM通道的PWM输出
  * @param  tim: TIM外设指针（如TIM1）
  * @param  channel: TIM通道（如TIM_CHANNEL_1）
  * @retval 无
  */
void tim_pwm_stop(TIM_TypeDef* tim, uint32_t channel)
{
  if (tim == TIM1)
  {
    HAL_TIM_PWM_Stop(&htim1, channel);   /* 停止PWM输出 */
  }
}

/**
  * @brief  设置PWM频率
  * @note   修改指定TIM通道的PWM频率，默认50%占空比
  * @param  tim: TIM外设指针（如TIM1）
  * @param  channel: TIM通道（如TIM_CHANNEL_1）
  * @param  frequency: PWM频率（Hz）
  * @retval 无
  */
void tim_pwm_set_frequency(TIM_TypeDef* tim, uint32_t channel, uint32_t frequency)
{
  if (tim == TIM1)
  {
    // 计算周期和脉冲宽度
    uint32_t timer_clock = HAL_RCC_GetPCLK1Freq();
    uint32_t period = (timer_clock / frequency) - 1;      /* 计算定时器周期 */
    uint32_t pulse = period / 2;                         /* 50%占空比 */

    // 更新TIM参数
    htim1.Init.Period = period;
    if (HAL_TIM_PWM_Init(&htim1) != HAL_OK)
    {
      // 初始化失败
    }

    // 更新通道比较值
    TIM_OC_InitTypeDef sConfigOC = {0};
    sConfigOC.OCMode = TIM_OCMODE_PWM1;                 /* PWM模式1 */
    sConfigOC.Pulse = pulse;                            /* 脉冲宽度 */
    sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;         /* 输出极性高 */
    sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;          /* 禁用快速模式 */
    
    if (HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, channel) != HAL_OK)
    {
      // 通道配置失败
    }
  }
}
