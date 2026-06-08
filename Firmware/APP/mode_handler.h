/**
  ******************************************************************************
  * @file    mode_handler.h
  * @brief   模式切换与按键事件分发模块头文件
  * @version 3.4
  * @date    2026-05-29
  * @note    本文件声明按键事件分发入口和手电筒模式的处理接口。
  *          mode_handler_callback() 是 button 模块注册的回调函数，
  *          负责物理→逻辑按键映射、自动专注防误触拦截、模式分发。
  ******************************************************************************
  */

#ifndef MODE_HANDLER_H
#define MODE_HANDLER_H

#include <stdint.h>
#include "app_state.h"

/* ==================== 按键事件分发入口 ==================== */

/**
  * @brief  按键事件回调入口(由button模块调用)
  * @note   物理按键→逻辑按键转换、自动专注冷却拦截、模式分发
  * @param  button_id   按键物理索引(0~4)
  * @param  button_type 按键事件类型(BUTTON_TYPE_*)
  */
void mode_handler_callback(uint8_t button_id, uint8_t button_type);

/* ==================== 手电筒模式 ==================== */

/** 手电筒模式主循环处理(所有LED白色最亮) */
void flashlight_mode_handle(void);

/** 手电筒模式按键处理(任何按键退出手电筒) */
void flashlight_mode_handle_button(uint8_t button_id, uint8_t button_type);

#endif
