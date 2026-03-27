/**
  ******************************************************************************
  * @file    piezo.h
  * @brief   蜂鸣器控制模块头文件
  * @version 2.0
  * @date    2026-03-04
  * @note    本文件定义了蜂鸣器控制相关的函数，用于产生各种提示音效
  *          采用非阻塞队列方式处理音效播放
  ******************************************************************************
  */

#ifndef PIEZO_H
#define PIEZO_H

/* Includes ------------------------------------------------------------------*/
#include <stdint.h>

/* Exported types ------------------------------------------------------------*/

/* Exported constants --------------------------------------------------------*/

/* Exported macro ------------------------------------------------------------*/

/* Exported functions prototypes ---------------------------------------------*/
/**
  * @brief  初始化蜂鸣器模块
  * @note   初始化TIM定时器用于蜂鸣器PWM控制
  * @param  无
  * @retval 无
  */
void piezo_init(void);

/**
  * @brief  播放指定频率和时长的音调
  * @note   通过PWM控制蜂鸣器产生指定频率的声音
  * @param  frequency: 音调频率（Hz）
  * @param  duration: 播放时长（ms）
  * @param  delay: 播放前的延迟时间（ms）
  * @retval 无
  */
void piezo_play_tone(uint32_t frequency, uint32_t duration, uint32_t delay);

/**
  * @brief  播放启动音效
  * @note   播放开机时的提示音效
  * @param  无
  * @retval 无
  */
void piezo_play_startup_jingle(void);

/**
  * @brief  停止蜂鸣器
  * @note   立即停止当前正在播放的音效
  * @param  无
  * @retval 无
  */
void piezo_stop(void);

/**
  * @brief  检查蜂鸣器是否正在播放
  * @note   返回蜂鸣器的当前状态
  * @param  无
  * @retval 1: 正在播放，0: 未播放
  */
uint8_t piezo_is_playing(void);

/**
  * @brief  播放开始音效
  * @note   播放倒计时开始时的提示音效
  * @param  无
  * @retval 无
  */
void piezo_play_start_sound(void);

/**
  * @brief  播放结束音效
  * @note   播放倒计时结束时的提示音效
  * @param  无
  * @retval 无
  */
void piezo_play_end_sound(void);

/**
  * @brief  播放停止音效
  * @note   播放倒计时停止时的提示音效
  * @param  无
  * @retval 无
  */
void piezo_play_stop_sound(void);

/**
  * @brief  播放动感警告音效
  * @note   播放有动感的警告音效，不是简单的嘀嘀嘀
  * @param  无
  * @retval 无
  */
void piezo_play_alert_sound(void);

/**
  * @brief  更新蜂鸣器状态
  * @note   处理音效队列，播放音效
  * @param  无
  * @retval 无
  */
void piezo_update(void);

/**
  * @brief  蜂鸣器测试播放
  * @note   处理音效队列，播放音效
  * @param  frequency: 音调频率（Hz）
  * @retval 无
  */
void piezo_test_play(uint32_t frequency);

#endif /* PIEZO_H */