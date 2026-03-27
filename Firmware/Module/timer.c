/**
  ******************************************************************************
  * @file    timer.c
  * @brief   定时器控制模块实现，用于专注时间管理
  * @version 1.0
  * @date    2026-03-01
  * @note   本文件实现了定时器系统的核心功能，包括状态管理、时间计算和按钮处理
  ******************************************************************************
  */

#include "timer.h"
#include "config.h"
#include "py32f0xx_hal.h"

/* 私有变量 ------------------------------------------------------------------*/
static timer_state_t current_state = TIMER_STATE_IDLE;  /* 当前定时器状态 */
static uint32_t start_time = 0;                         /* 开始时间戳（用于倒计时、宽限期和告警） */
static uint32_t duration = 0;                           /* 定时器持续时间（毫秒） */
static timer_event_callback_t event_callback = NULL;     /* 定时器事件回调函数 */

/* 函数实现 ------------------------------------------------------------------*/
/**
  * @brief  初始化定时器系统
  * @note   初始化定时器系统并设置默认值
  * @param  无
  * @retval 无
  */
void timer_init(void)
{
  current_state = TIMER_STATE_IDLE;    /* 初始状态为空闲 */
  start_time = 0;
  duration = 0;
  event_callback = NULL;               /* 初始化解调函数 */
}

/**
  * @brief  更新定时器状态
  * @note   周期性调用此函数以更新定时器状态并处理超时
  * @param  无
  * @retval 无
  */
void timer_update(void)
{
  uint32_t current_time = HAL_GetTick();  /* 获取当前系统时间 */
  timer_state_t old_state = current_state;
  
  // 直接处理各个状态
  switch (current_state)
  {
    case TIMER_STATE_PREPARING:
      // 检查准备状态是否完成
      if (current_time - start_time >= PREPARING_DURATION)
      {
        current_state = TIMER_STATE_RUNNING;  /* 切换到运行状态 */
        start_time = current_time;      /* 记录运行开始时间 */
      }
      break;
      
    case TIMER_STATE_RUNNING:
      // 检查倒计时是否完成
      if (current_time - start_time >= duration)
      {
        current_state = TIMER_STATE_GRACE_PERIOD;  /* 直接切换到宽限期状态 */
        start_time = current_time;      /* 记录宽限期开始时间 */
      }
      break;
      
    case TIMER_STATE_GRACE_PERIOD:
      // 检查宽限期是否过期
      if (current_time - start_time >= GRACE_PERIOD_DURATION)
      {
        current_state = TIMER_STATE_ALERTING;  /* 切换到告警状态 */
        start_time = current_time;      /* 记录告警开始时间 */
      }
      break;
      
    case TIMER_STATE_ALERTING:
      // 检查告警是否过期
      if (current_time - start_time >= ALERT_DURATION)
      {
        current_state = TIMER_STATE_IDLE;  /* 切换到空闲状态 */
      }
      break;
      
    default:
      break;
  }
  
  // 如果状态发生变化，调用回调函数
  if (current_state != old_state && event_callback != NULL)
  {
    event_callback(current_state);
  }
}

/**
  * @brief  获取当前定时器状态
  * @note   返回定时器的当前状态
  * @param  无
  * @retval 当前定时器状态
  */
timer_state_t timer_get_state(void)
{
  return current_state;
}

/**
  * @brief  获取指定状态的定时器进度
  * @note   返回指定状态的进度，范围0.0-1.0；如果当前状态与指定状态不匹配，返回0.0
  * @param  无
  * @retval 进度值（0.0-1.0）
  */
float timer_get_progress(void)
{
  uint32_t current_time = HAL_GetTick();
  uint32_t elapsed = current_time - start_time;
  
  switch (current_state)
  {
    case TIMER_STATE_PREPARING:
      if (elapsed >= PREPARING_DURATION)
      {
        return 1.0f;  /* 准备状态完成时返回1 */
      }
      return (float)elapsed / (float)PREPARING_DURATION;  /* 计算准备状态进度 */
      
    case TIMER_STATE_RUNNING:
      if (duration == 0)
      {
        return 0.0f;  /* 时长为0时返回0 */
      }
      if (elapsed >= duration)
      {
        return 1.0f;  /* 定时器完成时返回1 */
      }
      return (float)elapsed / (float)duration;  /* 计算倒计时进度 */
      
    case TIMER_STATE_GRACE_PERIOD:
      if (elapsed >= GRACE_PERIOD_DURATION)
      {
        return 1.0f;  /* 宽限期完成时返回1 */
      }
      return (float)elapsed / (float)GRACE_PERIOD_DURATION;  /* 计算宽限期进度 */
      
    case TIMER_STATE_ALERTING:
      if (elapsed >= ALERT_DURATION)
      {
        return 1.0f;  /* 告警期完成时返回1 */
      }
      return (float)elapsed / (float)ALERT_DURATION;  /* 计算告警期进度 */
      
    default:
      return 0.0f;  /* 其他状态返回0 */
  }
}

/**
  * @brief  启动定时器
  * @note   开始指定时长的定时器
  * @param  ms: 定时器时长（毫秒）
  * @retval 无
  */
void timer_start(uint32_t ms)
{
  start_time = HAL_GetTick();            /* 记录开始时间 */
  duration = ms;                         /* 设置定时器时长 */
  current_state = TIMER_STATE_PREPARING; /* 切换到准备状态 */
}

/**
  * @brief  停止定时器
  * @note   停止当前定时器并重置状态
  * @param  无
  * @retval 无
  */
void timer_stop(void)
{
  timer_state_t old_state = current_state;
  start_time = 0;
  duration = 0;
  current_state = TIMER_STATE_IDLE;  /* 切换到空闲状态 */
  
  // 如果状态发生变化，调用回调函数
  if (current_state != old_state && event_callback != NULL)
  {
    event_callback(current_state);
  }
}

/**
  * @brief  设置定时器事件回调函数
  * @note   当定时器状态变化时调用此回调函数
  * @param  callback: 回调函数指针
  * @retval 无
  */
void timer_set_event_callback(timer_event_callback_t callback)
{
  event_callback = callback;
}
