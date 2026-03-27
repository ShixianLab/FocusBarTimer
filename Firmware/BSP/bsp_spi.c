/**
  ******************************************************************************
  * @file    bsp_spi.c
  * @brief   SPI外设驱动实现，用于WS2812 LED控制
  * @version 1.0
  * @date    2026-03-01
  * @note    本文件实现了SPI的初始化和数据发送功能，使用SPI1驱动WS2812 LED
  ******************************************************************************
  */

#include "bsp_spi.h"
#include "py32f002b_hal_spi.h"

/* 私有变量 ------------------------------------------------------------------*/
static SPI_HandleTypeDef hspi1 = {0};          /* SPI1句柄 */

/* 私有函数原型 --------------------------------------------------------------*/

/* 函数实现 ------------------------------------------------------------------*/
/**
  * @brief  初始化SPI外设
  * @note   配置SPI1为主机模式，6MHz时钟，用于驱动WS2812 LED
  * @param  无
  * @retval 无
  */
void spi_config(void)
{
  // 初始化SPI1
  hspi1.Instance = SPI1;                                                          /* 使用SPI1 */
  hspi1.Init.Mode = SPI_MODE_MASTER;                                             /* 主机模式 */
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;                                   /* 全双工模式 */
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;                                       /* 8位数据长度 */
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;                                     /* 时钟极性低 */
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;                                         /* 第一边沿采样 */
  hspi1.Init.NSS = SPI_NSS_SOFT;                                                 /* 软件NSS模式 */
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_4;                        /* 6MHz时钟 (24MHz / 4) */
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;                                        /* 最高位优先 */
  
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    // 初始化失败
  }
}

/**
  * @brief  通过SPI发送数据
  * @note   用于向WS2812 LED发送控制数据
  * @param  data: 要发送的数据缓冲区
  * @param  size: 要发送的数据大小（字节）
  * @retval 无
  */
void spi_transmit(uint8_t* data, uint32_t size)
{
  HAL_SPI_Transmit(&hspi1, data, size, 100);  /* 发送数据，超时时间100ms */
}

/*
void spi_receive(uint8_t* data, uint32_t size)
{
  HAL_SPI_Receive(&hspi1, data, size, 100);
}
*/
