/**
  ******************************************************************************
  * @file    timer.c
  * @brief   定时器控制模块实现，用于专注时间管理
  * @version 2.0
  * @date    2026-03-06
  * @note    本文件实现了软件定时器系统的核心功能，基于HAL_GetTick()计时。
  *          支持启动/停止/暂停/恢复操作，以及进度查询。
  *          暂停时记录剩余时间，恢复时以剩余时间重新开始计时。
  ******************************************************************************
  */

#include "timer.h"

/**
 * @brief 定时器模块私有变量
 */
static bool timer_running = false;                         /* 定时器运行状态: true=正在计时, false=已停止 */
static uint32_t start_time = 0;                           /* 本轮计时的开始时间戳(ms) */
static uint32_t duration = 0;                             /* 本轮计时的总持续时间(ms) */
static uint32_t paused_remaining = 0;                     /* 暂停时保存的剩余时间(ms)，用于恢复计时 */
static bool timer_paused_flag = false;                    /* 定时器暂停标志: true=已暂停, false=未暂停 */

/* 函数实现 ------------------------------------------------------------------*/
/**
  * @brief  初始化定时器系统
  * @note   将所有状态变量清零，定时器处于停止状态
  * @param  无
  * @retval 无
  */
void timer_init(void)
{
  timer_running = false;
  start_time = 0;
  duration = 0;
  paused_remaining = 0;
  timer_paused_flag = false;
}

/**
  * @brief  更新定时器状态
  * @note   检查定时器是否已完成(当前时间 - 开始时间 >= 持续时间)。
  *         完成后将timer_running设为false。需在主循环中周期性调用。
  * @param  current_time: 当前系统时间戳(ms)，通常传入HAL_GetTick()
  * @retval 无
  */
void timer_update(uint32_t current_time)
{
  // 定时器未运行时，直接返回
  if (!timer_running) {
    return;
  }

  // 检查定时器是否完成
  if (current_time - start_time >= duration) {
    timer_running = false;
  }
}

/**
  * @brief  获取定时器进度
  * @note   返回定时器的当前进度，范围0.0-1.0。
  *         计算公式: progress = elapsed / duration
  *         未运行时返回0.0，已超时返回1.0。
  * @param  current_time: 当前系统时间戳(ms)
  * @retval 进度值（0.0-1.0）
  */
float timer_get_progress(uint32_t current_time)
{
  if (!timer_running) {
    return 0.0f;
  }

  uint32_t elapsed = current_time - start_time;

  if (duration == 0) {
    return 0.0f;
  }

  if (elapsed >= duration) {
    return 1.0f;
  }

  return (float)elapsed / (float)duration;
}

/**
  * @brief  启动定时器
  * @note   以当前时间为起点，开始指定时长的计时。
  *         启动后会清除暂停状态。
  * @param  current_time: 当前系统时间戳(ms)
  * @param  ms: 定时器时长（毫秒）
  * @retval 无
  */
void timer_start(uint32_t current_time, uint32_t ms)
{
  start_time = current_time;  /* 记录开始时间 */
  duration = ms;               /* 设置定时器时长 */
  timer_running = true;        /* 开始运行 */
}

/**
  * @brief  停止定时器
  * @note   停止当前定时器并重置所有状态(包括暂停状态和剩余时间)。
  * @param  无
  * @retval 无
  */
void timer_stop(void)
{
  start_time = 0;
  duration = 0;
  timer_running = false;
  timer_paused_flag = false;
  paused_remaining = 0;
}

/**
  * @brief  检查定时器是否完成
  * @note   定时器未运行时也返回true(视为已完成)。
  *         运行中时判断当前时间是否已超过计时终点。
  * @param  current_time: 当前系统时间戳(ms)
  * @retval true: 定时器已完成或未运行，false: 定时器仍在运行
  */
bool timer_is_finished(uint32_t current_time)
{
  if (!timer_running) {
    return true;
  }

  return (current_time - start_time >= duration);
}

/**
  * @brief  检查定时器是否正在运行
  * @note   仅检查运行状态，不区分暂停和活跃。
  *         暂停状态时timer_running=false，此函数返回false。
  * @param  无
  * @retval true: 定时器正在运行，false: 定时器已停止或暂停
  */
bool timer_is_running(void)
{
  return timer_running;
}

/**
  * @brief  暂停定时器
  * @note   保存当前剩余时间到paused_remaining，将timer_running设为false。
  *         若定时器未运行或已暂停则直接返回。
  *         暂停后可通过timer_resume()恢复计时。
  * @param  current_time: 当前系统时间戳(ms)
  * @retval 无
  */
void timer_pause(uint32_t current_time)
{
  if (!timer_running || timer_paused_flag) return;

  // 计算已过时间，剩余时间 = 总时长 - 已过时间
  uint32_t elapsed = current_time - start_time;
  if (elapsed < duration) {
    paused_remaining = duration - elapsed;
  } else {
    paused_remaining = 0;
  }
  timer_paused_flag = true;
  timer_running = false;  // 暂停时停止运行，恢复时重新启动
}

/**
  * @brief  恢复定时器
  * @note   将start_time前移暂停时长，保持duration不变，使进度与暂停前一致。
  *         若未暂停(paused_flag=false)则直接返回。
  * @param  current_time: 当前系统时间戳(ms)
  * @retval 无
  */
void timer_resume(uint32_t current_time)
{
  if (!timer_paused_flag) return;

  if (paused_remaining > 0) {
    uint32_t elapsed_at_pause = duration - paused_remaining;
    start_time = current_time - elapsed_at_pause;
    timer_running = true;
  }
  timer_paused_flag = false;
  paused_remaining = 0;
}

/**
  * @brief  检查定时器是否处于暂停状态
  * @param  无
  * @retval true: 定时器已暂停，false: 定时器未暂停
  */
bool timer_is_paused(void)
{
  return timer_paused_flag;
}
