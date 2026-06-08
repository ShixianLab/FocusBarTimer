/**
  ******************************************************************************
  * @file    modes.h
  * @brief   模式处理模块头文件 - 专注模式与设置模式的接口声明
  * @version 3.4
  * @date    2026-05-29
  * @note    本文件声明各模式的周期处理函数和按键事件处理函数。
  *          由 mode_handler.c 的 mode_handler_callback() 调度，
  *          和 main.c 的 scheduler_update() 驱动。
  *
  *          专注模式接口:
  *          - focus_mode_handle():        主循环定时器推进 + LED渲染
  *          - focus_mode_handle_button(): 按键事件(退出/切换效果/跳阶段)
  *          - focus_mode_get_focus/rest_duration(): 时长计算
  *
  *          设置模式接口:
  *          - setting_mode_handle():        主循环LED显示
  *          - setting_mode_handle_button(): 按键事件(调整LED数/保存/切换阶段)
  ******************************************************************************
  */

#ifndef MODES_H
#define MODES_H

#include <stdint.h>
#include "app_state.h"

/* ==================== 专注模式: 时长计算 ==================== */

/** 计算当前按键对应的专注时长(ms) */
uint32_t focus_mode_get_focus_duration(void);

/** 计算当前按键对应的休息时长(ms)，0表示无休息阶段 */
uint32_t focus_mode_get_rest_duration(void);

/* ==================== 专注模式: 主循环与按键处理 ==================== */

/** 专注模式主循环处理(定时器推进+LED渲染)，每10ms调用 */
void focus_mode_handle(void);

/** 专注模式按键事件处理(长按退出/多键长按/双击手电筒/短按切换效果) */
void focus_mode_handle_button(uint8_t button_id, uint8_t button_type);

/* ==================== 设置模式: 主循环与按键处理 ==================== */

/** 设置模式主循环处理(LED显示当前配置)，每10ms调用 */
void setting_mode_handle(void);

/** 设置模式按键事件处理(短按调整LED数/长按确认) */
void setting_mode_handle_button(uint8_t button_id, uint8_t button_type);

#endif
