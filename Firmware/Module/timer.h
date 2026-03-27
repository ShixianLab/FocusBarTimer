/**
  ******************************************************************************
  * @file    timer.h
  * @brief   定时器控制模块头文件，用于专注时间管理
  * @version 1.0
  * @date    2026-02-28
  * @note    本文件定义了定时器系统的状态和控制函数，用于实现专注时间管理功能
  ******************************************************************************
  */

#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>
#include <stdbool.h>

// 定时器状态枚举
typedef enum {
    TIMER_STATE_IDLE = 0,         /* 定时器空闲状态 */
    TIMER_STATE_PREPARING = 1,    /* 定时器准备状态 */
    TIMER_STATE_RUNNING = 2,      /* 定时器运行状态 */
    TIMER_STATE_GRACE_PERIOD = 3, /* 定时器宽限期状态 */
    TIMER_STATE_ALERTING = 4      /* 定时器提醒状态（错过） */
} timer_state_t;

// 定时器事件回调函数类型
typedef void (*timer_event_callback_t)(timer_state_t state);

// 定时器控制函数
/**
  * @brief  初始化定时器系统
  * @note   初始化定时器系统并设置默认值
  * @param  无
  * @retval 无
  */
void timer_init(void);

/**
  * @brief  更新定时器状态
  * @note   周期性调用此函数以更新定时器状态并处理超时
  * @param  无
  * @retval 无
  */
void timer_update(void);

/**
  * @brief  获取当前定时器状态
  * @note   返回定时器的当前状态
  * @param  无
  * @retval 当前定时器状态
  */
timer_state_t timer_get_state(void);

/**
  * @brief  获取指定状态的定时器进度
  * @note   返回指定状态的进度，范围0.0-1.0；如果当前状态与指定状态不匹配，返回0.0
  * @param  无
  * @retval 进度值（0.0-1.0）
  */
float timer_get_progress(void);

/**
  * @brief  启动定时器
  * @note   开始指定时长的定时器
  * @param  ms: 定时器时长（毫秒）
  * @retval 无
  */
void timer_start(uint32_t ms);
	
/**
* @brief  停止定时器
* @note   停止当前定时器并重置状态
* @param  无
* @retval 无
*/
void timer_stop(void);

/**
  * @brief  设置定时器事件回调函数
  * @note   当定时器状态变化时调用此回调函数
  * @param  callback: 回调函数指针
  * @retval 无
  */
void timer_set_event_callback(timer_event_callback_t callback);

#endif // TIMER_H
