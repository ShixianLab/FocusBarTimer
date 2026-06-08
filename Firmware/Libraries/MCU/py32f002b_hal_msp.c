/**
  ******************************************************************************
  * @file    py32f002b_hal_msp.c
  * @author  MCU Application Team
  * @brief   This file provides code for the MSP Initialization
  *          and de-Initialization codes.
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2023 Puya Semiconductor Co.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by Puya under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  * @attention
  *
  * <h2><center>&copy; Copyright (c) 2016 STMicroelectronics.
  * All rights reserved.</center></h2>
  *
  * This software component is licensed by ST under BSD 3-Clause license,
  * the "License"; You may not use this file except in compliance with the
  * License. You may obtain a copy of the License at:
  *                        opensource.org/licenses/BSD-3-Clause
  *
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "py32f0xx_hal.h"        /* PY32F0系列HAL库头文件 */

/* Private typedef -----------------------------------------------------------*/
/* Private define ------------------------------------------------------------*/
/* Private macro -------------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
/* Private function prototypes -----------------------------------------------*/
/* External functions --------------------------------------------------------*/

/**
  * @brief Initialize global MSP
  */
void HAL_MspInit(void)
{
  __HAL_RCC_SYSCFG_CLK_ENABLE();
  __HAL_RCC_PWR_CLK_ENABLE();
}

/**
  * @brief Initialize ADC MSP
  */
void HAL_ADC_MspInit(ADC_HandleTypeDef *hadc)
{
	GPIO_InitTypeDef GPIO_InitStruct = {0};
	
	__HAL_RCC_ADC_CLK_ENABLE();  /* 使能ADC时钟 */
	__HAL_RCC_GPIOB_CLK_ENABLE(); 
	
  GPIO_InitStruct.Pin = GPIO_PIN_1;
  GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);       
}

/**
  * @brief DEInitialize ADC MSP
  */
void HAL_ADC_MspDeInit(ADC_HandleTypeDef *hadc)
{
	__HAL_RCC_ADC_CLK_DISABLE();      
}

/**
  * @brief Initialize TIM MSP
  */
void HAL_TIM_Base_MspInit(TIM_HandleTypeDef *htim)
{
  GPIO_InitTypeDef   GPIO_InitStruct = {0};
	
  __HAL_RCC_TIM1_CLK_ENABLE();                              
  __HAL_RCC_GPIOA_CLK_ENABLE();                                     

  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;                   
  GPIO_InitStruct.Pull = GPIO_PULLUP;                       
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  
  GPIO_InitStruct.Pin = GPIO_PIN_5;
  GPIO_InitStruct.Alternate = GPIO_AF2_TIM1;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

/**
  * @brief DEInitialize TIM MSP
  */
void HAL_TIM_Base_MspDeInit(TIM_HandleTypeDef *htim)
{
  __HAL_RCC_TIM1_CLK_DISABLE();                                      
}

/**
  * @brief Initialize MSP for SPI.
  */
void HAL_SPI_MspInit(SPI_HandleTypeDef *hspi)
{
	/*
    PA7   ------> MOSI
  */
	// 使能GPIOA和GPIOB时钟
  __HAL_RCC_GPIOA_CLK_ENABLE();
  
  // 配置MOSI引脚 (PA0)
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  GPIO_InitStruct.Pin = GPIO_PIN_0;
  GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
  GPIO_InitStruct.Alternate = GPIO_AF0_SPI1; // SPI1的复用功能
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
  
  // 使能SPI1时钟
  __HAL_RCC_SPI1_CLK_ENABLE();
}

/**
  * @brief DEInitialize MSP for SPI.
  */
void HAL_SPI_MspDeInit(SPI_HandleTypeDef *hspi)
{
  __HAL_RCC_SPI1_CLK_DISABLE();
}

