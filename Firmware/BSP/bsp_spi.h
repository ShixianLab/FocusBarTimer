/**
  ******************************************************************************
  * @file    bsp_spi.h
  * @brief   SPI外设驱动头文件，用于WS2812 LED控制
  * @version 1.0
  * @date    2026-03-01
  * @note    本文件定义了SPI的初始化和数据发送函数，用于驱动WS2812 LED
  ******************************************************************************
  */

#ifndef BSP_SPI_H
#define BSP_SPI_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
  * @brief  初始化SPI外设
  * @note   使能SPI1时钟并配置SPI模块，用于驱动WS2812 LED
  * @param  无
  * @retval 无
  */
void spi_config(void);

/**
  * @brief  通过SPI发送数据
  * @note   用于向WS2812 LED发送控制数据
  * @param  data: 要发送的数据缓冲区
  * @param  size: 要发送的数据大小（字节）
  * @retval 无
  */
void spi_transmit(uint8_t* data, uint32_t size);

/**
  * @brief  通过SPI接收数据
  * @note   预留函数，暂未实现
  * @param  data: 存储接收数据的缓冲区
  * @param  size: 要接收的数据大小（字节）
  * @retval 无
  */
// void spi_receive(uint8_t* data, uint32_t size);

#ifdef __cplusplus
}
#endif

#endif // BSP_SPI_H
