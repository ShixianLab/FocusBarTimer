/**
  ******************************************************************************
  * @file    timer.h
  * @brief   定时器控制模块头文件，用于专注时间管理
  * @version 2.0
  * @date    2026-03-06
  * @note    本文件定义了软件定时器系统的控制函数，基于HAL_GetTick()计时。
  *          支持启动/停止/暂停/恢复操作。
  *          暂停时保存剩余时间，恢复时以剩余时间重新计时。
  ******************************************************************************
  */

#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>
#include <stdbool.h>

/**
  * @brief  初始化定时器系统
  * @note   将所有状态变量清零，定时器处于停止状态
  * @param  无
  * @retval 无
  */
void timer_init(void);

/**
  * @brief  更新定时器状态
  * @note   检查定时器是否已完成(当前时间 - 开始时间 >= 持续时间)。
  *         需在主循环中周期性调用。
  * @param  current_time: 当前系统时间戳(ms)，通常传入HAL_GetTick()
  * @retval 无
  */
void timer_update(uint32_t current_time);

/**
  * @brief  获取定时器进度
  * @note   返回当前进度，计算公式: progress = elapsed / duration。
  *         未运行返回0.0，已超时返回1.0。
  * @param  current_time: 当前系统时间戳(ms)
  * @retval 进度值（0.0-1.0）
  */
float timer_get_progress(uint32_t current_time);

/**
  * @brief  启动定时器
  * @note   以当前时间为起点，开始指定时长的计时
  * @param  current_time: 当前系统时间戳(ms)
  * @param  ms: 定时器时长（毫秒）
  * @retval 无
  */
void timer_start(uint32_t current_time, uint32_t ms);

/**
  * @brief  停止定时器
  * @note   停止当前定时器并重置所有状态(包括暂停状态)
  * @param  无
  * @retval 无
  */
void timer_stop(void);

/**
  * @brief  检查定时器是否完成
  * @note   定时器未运行时也返回true(视为已完成)。
  *         运行中时判断当前时间是否已超过计时终点。
  * @param  current_time: 当前系统时间戳(ms)
  * @retval true: 定时器已完成或未运行，false: 定时器仍在运行
  */
bool timer_is_finished(uint32_t current_time);

/**
  * @brief  检查定时器是否正在运行
  * @note   暂停状态时返回false(timer_running在暂停时被设为false)
  * @param  无
  * @retval true: 定时器正在运行，false: 定时器已停止或暂停
  */
bool timer_is_running(void);

/**
  * @brief  暂停定时器
  * @note   保存当前剩余时间，停止计时。可通过timer_resume()恢复。
  *         若定时器未运行或已暂停则直接返回。
  * @param  current_time: 当前系统时间戳(ms)
  * @retval 无
  */
void timer_pause(uint32_t current_time);

/**
  * @brief  恢复定时器
  * @note   将start_time前移暂停时长，保持duration不变，使进度与暂停前一致。
  *         若未暂停则直接返回。
  * @param  current_time: 当前系统时间戳(ms)
  * @retval 无
  */
void timer_resume(uint32_t current_time);

/**
  * @brief  检查定时器是否处于暂停状态
  * @param  无
  * @retval true: 定时器已暂停，false: 定时器未暂停
  */
bool timer_is_paused(void);

#endif // TIMER_H
