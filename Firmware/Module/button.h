/**
  ******************************************************************************
  * @file    button.h
  * @brief   按键管理模块头文件
  * @version 1.0
  * @date    2026-03-03
  * @note    本文件定义了按键管理相关的函数和常量
  ******************************************************************************
  */

#ifndef BUTTON_H
#define BUTTON_H

#include <stdint.h>
#include <stdbool.h>
#include "py32f0xx_hal.h"

// 按键配置
#define BUTTON_DEBOUNCE_TIME 20       // 按钮去抖时间
#define BUTTON_LONG_PRESS_TIME 1000  // 长按判定时间（毫秒）
// 按键状态
#define BUTTON_STATE_PRESSED        GPIO_PIN_SET
#define BUTTON_STATE_RELEASED       GPIO_PIN_RESET
// 按键类型
#define BUTTON_TYPE_SHORT_PRESS 0  // 短按
#define BUTTON_TYPE_LONG_PRESS  1  // 长按

// 按键定义
#define NUM_BUTTON 5

// button01
#define BUTTON01_INDEX 0
#define BUTTON01_PIN                GPIO_PIN_4
#define BUTTON01_PORT               GPIOB
// button02
#define BUTTON02_INDEX 1
#define BUTTON02_PIN                GPIO_PIN_3
#define BUTTON02_PORT               GPIOB
// button03
#define BUTTON03_INDEX 2
#define BUTTON03_PIN                GPIO_PIN_2
#define BUTTON03_PORT               GPIOB
// button04
#define BUTTON04_INDEX 3
#define BUTTON04_PIN                GPIO_PIN_0
#define BUTTON04_PORT               GPIOB
// button05
#define BUTTON05_INDEX 4
#define BUTTON05_PIN                GPIO_PIN_1
#define BUTTON05_PORT               GPIOA



// 按键事件处理回调函数类型
typedef void (*button_callback_t)(uint8_t button_id, uint8_t button_type);

// 初始化按键模块
void button_init(void);

// 更新按键状态
void button_update(void);

// 设置按键按下回调函数
void button_set_callback(button_callback_t callback);

// 获取按键状态
bool button_is_pressed(uint8_t button_id);

// 获取指定按键状态
uint8_t button_get_state(uint16_t pin, GPIO_TypeDef* port);

#endif /* BUTTON_H */
