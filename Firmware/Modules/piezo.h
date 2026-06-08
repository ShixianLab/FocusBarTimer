/**
  ******************************************************************************
  * @file    piezo.h
  * @brief   蜂鸣器控制模块头文件 (合并bsp_tim)
  * @version 2.0
  * @note    本文件定义了蜂鸣器控制相关的函数，用于产生各种提示音效。
  *          采用非阻塞队列方式处理音效播放，通过TIM1 PWM驱动蜂鸣器。
  *
  *          队列状态机:
  *          IDLE --(出队,delay>0)--> DELAYING --(delay超时)--> PLAYING
  *          IDLE --(出队,delay=0)--> PLAYING --(duration超时)--> IDLE
  *          DELAYING --(delay超时,freq=0)--> IDLE (静音间隔)
  *
  *          TIM PWM驱动(bsp_tim)已合并到piezo.c中，
  *          tim_pwm_*函数通过本头文件对外声明，供main.c等外部模块使用。
  ******************************************************************************
  */

#ifndef PIEZO_H
#define PIEZO_H

/* Includes ------------------------------------------------------------------*/
#include <stdint.h>
#include <stdbool.h>
#include "py32f002b_hal_tim.h"

/* Exported types ------------------------------------------------------------*/

/* Exported constants --------------------------------------------------------*/

/* Exported macro ------------------------------------------------------------*/

/* ==================== TIM PWM接口(原bsp_tim) ==================== */

void tim_pwm_init(TIM_TypeDef* tim, uint32_t channel, uint32_t frequency, uint32_t duty_cycle);
void tim_pwm_deinit(void);
void tim_pwm_start(TIM_TypeDef* tim, uint32_t channel);
void tim_pwm_stop(TIM_TypeDef* tim, uint32_t channel);
void tim_pwm_set_frequency(TIM_TypeDef* tim, uint32_t channel, uint32_t frequency);

/* ==================== 蜂鸣器控制接口 ==================== */

/**
  * @brief  初始化蜂鸣器模块
  * @note   初始化TIM1为PWM模式(4kHz, 50%占空比)，清空音效队列和状态
  * @param  无
  * @retval 无
  */
void piezo_init(void);

/**
  * @brief  关闭蜂鸣器模块
  * @note   反初始化TIM1 PWM外设
  * @param  无
  * @retval 无
  */
void piezo_deinit(void);

/**
  * @brief  播放指定频率和时长的音调(入队)
  * @note   非阻塞操作，将音效加入队列，实际播放在piezo_update()中完成。
  *         frequency=0表示静音间隔，用于分隔不同音效段。
  * @param  frequency: 音调频率（Hz），0=静音
  * @param  duration: 播放时长（ms）
  * @param  delay: 播放前的延迟时间（ms），用于音效间的间隔
  * @retval 无
  */
void piezo_play_tone(uint32_t frequency, uint32_t duration, uint32_t delay);



/**
  * @brief  停止蜂鸣器
  * @note   立即停止当前正在播放的音效，停止PWM输出，并清空队列
  * @param  无
  * @retval 无
  */
void piezo_stop(void);

/**
  * @brief  检查蜂鸣器是否正在播放
  * @note   状态机非IDLE或队列非空时返回1
  * @param  无
  * @retval 1: 正在播放或队列有待播放音效，0: 完全空闲
  */
uint8_t piezo_is_playing(void);

/**
  * @brief  播放开始音效
  * @note   上升音调(1kHz->1.5kHz) + 1秒静音间隔。若当前正在播放则跳过。
  * @param  无
  * @retval 无
  */
void piezo_play_start_sound(void);

/**
  * @brief  播放结束音效
  * @note   下降音调(1.5kHz->1kHz->500Hz) + 1秒静音间隔。若当前正在播放则跳过。
  * @param  无
  * @retval 无
  */
void piezo_play_end_sound(void);

/**
  * @brief  播放停止音效
  * @note   下降音调(800Hz->600Hz) + 1秒静音间隔。若当前正在播放则跳过。
  * @param  无
  * @retval 无
  */
void piezo_play_stop_sound(void);

/**
 * @brief  播放动感警告音效
 * @note   起伏音调(800->1000->1200->1000->800Hz) + 1秒静音间隔。
 *         若当前正在播放则跳过。
 * @param  无
 * @retval 无
 */
void piezo_play_alert_sound(void);

/**
  * @brief  播放声音开启确认音效
  * @note   三连升调(800->1000->1200Hz)，清脆明快的"叮叮叮"上升音，
  *         提示用户声音已开启。若当前正在播放则跳过。
  * @param  无
  * @retval 无
  */
void piezo_play_sound_on_confirmation(void);

/**
  * @brief  更新蜂鸣器状态机(主循环调用)
  * @note   处理音效队列，根据状态(IDLE/DELAYING/PLAYING)驱动音效播放。
  *         必须在主循环中周期性调用。
  * @param  无
  * @retval 无
  */
void piezo_update(void);

#endif /* PIEZO_H */
