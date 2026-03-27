/**
  ******************************************************************************
  * @file    piezo.c
  * @brief   蜂鸣器控制模块实现
  * @version 2.0
  * @date    2026-03-04
  * @note    本文件实现了蜂鸣器控制功能，通过TIM1的PWM输出驱动蜂鸣器产生声音
  *          采用非阻塞队列方式处理音效播放
  ******************************************************************************
  */

#include "piezo.h"
#include "bsp_tim.h"
#include "py32f0xx_hal.h"

/* 私有定义 ------------------------------------------------------------------*/
#define PIEZO_QUEUE_SIZE 10  /* 音效队列大小 */

/* 音效结构定义 */
typedef struct {
  uint32_t frequency;  /* 频率（Hz） */
  uint32_t duration;   /* 持续时间（ms） */
  uint32_t delay;      /* 延迟时间（ms） */
} piezo_tone_t;

/* 蜂鸣器状态 */
typedef enum {
  PIEZO_STATE_IDLE = 0,     /* 空闲状态 */
  PIEZO_STATE_PLAYING = 1,  /* 播放状态 */
  PIEZO_STATE_DELAYING = 2  /* 延迟状态 */
} piezo_state_t;

/* 私有变量 ------------------------------------------------------------------*/
static piezo_tone_t tone_queue[PIEZO_QUEUE_SIZE];  /* 音效队列 */
static uint8_t queue_head = 0;                     /* 队列头索引 */
static uint8_t queue_tail = 0;                     /* 队列尾索引 */
static uint8_t queue_count = 0;                    /* 队列中的音效数量 */
static piezo_state_t piezo_state = PIEZO_STATE_IDLE; /* 蜂鸣器状态 */
static uint32_t state_start_time = 0;              /* 状态开始时间戳 */
static uint32_t current_frequency = 0;             /* 当前频率（Hz） */

/* 私有函数原型 --------------------------------------------------------------*/
static uint8_t piezo_queue_is_empty(void);
static uint8_t piezo_queue_is_full(void);
static void piezo_queue_enqueue(piezo_tone_t tone);
static piezo_tone_t piezo_queue_dequeue(void);

/* 函数实现 ------------------------------------------------------------------*/
/**
  * @brief  初始化蜂鸣器模块
  * @note   初始化TIM1为PWM模式，用于蜂鸣器控制
  * @param  无
  * @retval 无
  */
void piezo_init(void)
{
  // 初始化TIM1，设置为4kHz频率，50%占空比
  tim_pwm_config(TIM1,TIM_CHANNEL_1,4000,50);
  
  // 初始化队列
  queue_head = 0;
  queue_tail = 0;
  queue_count = 0;
  piezo_state = PIEZO_STATE_IDLE;
  state_start_time = 0;
  current_frequency = 0;
}

/**
  * @brief  检查队列是否为空
  * @param  无
  * @retval 1: 队列为空，0: 队列不为空
  */
static uint8_t piezo_queue_is_empty(void)
{
  return (queue_count == 0);
}

/**
  * @brief  检查队列是否已满
  * @param  无
  * @retval 1: 队列已满，0: 队列未满
  */
static uint8_t piezo_queue_is_full(void)
{
  return (queue_count >= PIEZO_QUEUE_SIZE);
}

/**
  * @brief  将音效加入队列
  * @param  tone: 音效结构体
  * @retval 无
  */
static void piezo_queue_enqueue(piezo_tone_t tone)
{
  if (!piezo_queue_is_full()) {
    tone_queue[queue_tail] = tone;
    queue_tail = (queue_tail + 1) % PIEZO_QUEUE_SIZE;
    queue_count++;
  }
}

/**
  * @brief  从队列中取出音效
  * @param  无
  * @retval 音效结构体
  */
static piezo_tone_t piezo_queue_dequeue(void)
{
  piezo_tone_t tone = {0, 0, 0};
  if (!piezo_queue_is_empty()) {
    tone = tone_queue[queue_head];
    queue_head = (queue_head + 1) % PIEZO_QUEUE_SIZE;
    queue_count--;
  }
  return tone;
}

/**
  * @brief  播放指定频率和时长的音调
  * @note   将音效加入队列，非阻塞操作
  * @param  frequency: 音调频率（Hz）
  * @param  duration: 播放时长（ms）
  * @param  delay: 播放前的延迟时间（ms）
  * @retval 无
  */
void piezo_play_tone(uint32_t frequency, uint32_t duration, uint32_t delay)
{
  piezo_tone_t tone = {frequency, duration, delay};
  piezo_queue_enqueue(tone);
}

/**
  * @brief  停止蜂鸣器
  * @note   立即停止当前正在播放的音效，并清空队列
  * @param  无
  * @retval 无
  */
void piezo_stop(void)
{
  // 停止PWM输出
  tim_pwm_stop(TIM1, TIM_CHANNEL_1);
  
  // 清除播放状态
  piezo_state = PIEZO_STATE_IDLE;
  state_start_time = 0;
  current_frequency = 0;
  
  // 清空队列
  queue_head = 0;
  queue_tail = 0;
  queue_count = 0;
}

/**
  * @brief  检查蜂鸣器是否正在播放
  * @note   检查播放是否超时，超时则自动停止
  * @param  无
  * @retval 1: 正在播放，0: 未播放
  */
uint8_t piezo_is_playing(void)
{
  return (piezo_state != PIEZO_STATE_IDLE) || !piezo_queue_is_empty();
}

/**
  * @brief  播放开始音效
  * @note   播放倒计时开始时的提示音效
  * @param  无
  * @retval 无
  */
void piezo_play_start_sound(void)
{
  // 检查是否有音效正在播放，如果有则直接返回
  if (piezo_is_playing()) {
    return;
  }
  piezo_play_tone(1000, 100, 0);  /* 1kHz，100ms */
  piezo_play_tone(1500, 100, 50); /* 1.5kHz，100ms，50ms延迟 */
  
  // 添加静音间隔，避免连续播放的反效果
  piezo_play_tone(0, 1000, 0);     /* 1秒静音间隔 */
}

/**
  * @brief  播放结束音效
  * @note   播放倒计时结束时的提示音效
  * @param  无
  * @retval 无
  */
void piezo_play_end_sound(void)
{
  // 检查是否有音效正在播放，如果有则直接返回
  if (piezo_is_playing()) {
    return;
  }
  piezo_play_tone(1500, 100, 0);  /* 1.5kHz，100ms */
  piezo_play_tone(1000, 100, 50);  /* 1kHz，100ms，50ms延迟 */
  piezo_play_tone(500, 100, 50);   /* 500Hz，100ms，50ms延迟 */
  
  // 添加静音间隔，避免连续播放的反效果
  piezo_play_tone(0, 1000, 0);     /* 1秒静音间隔 */
}

/**
  * @brief  播放停止音效
  * @note   播放倒计时停止时的提示音效
  * @param  无
  * @retval 无
  */
void piezo_play_stop_sound(void)
{
  // 检查是否有音效正在播放，如果有则直接返回
  if (piezo_is_playing()) {
    return;
  }
  piezo_play_tone(800, 100, 0);   /* 800Hz，100ms */
  piezo_play_tone(600, 100, 50);   /* 600Hz，100ms，50ms延迟 */
  
  // 添加静音间隔，避免连续播放的反效果
  piezo_play_tone(0, 1000, 0);     /* 1秒静音间隔 */
}

/**
  * @brief  播放动感警告音效
  * @note   播放有动感的警告音效，不是简单的嘀嘀嘀
  * @param  无
  * @retval 无
  */
void piezo_play_alert_sound(void)
{
  // 检查是否有音效正在播放，如果有则直接返回
  if (piezo_is_playing()) {
    return;
  }

  // 动感警告音效：上升音调 + 下降音调组合
  piezo_play_tone(800, 100, 0);    /* 800Hz，100ms */
  piezo_play_tone(1000, 100, 50);   /* 1000Hz，100ms，50ms延迟 */
  piezo_play_tone(1200, 100, 50);   /* 1200Hz，100ms，50ms延迟 */
  piezo_play_tone(1000, 100, 50);   /* 1000Hz，100ms，50ms延迟 */
  piezo_play_tone(800, 100, 50);    /* 800Hz，100ms，50ms延迟 */
  
  // 添加静音间隔，避免连续播放的反效果
  piezo_play_tone(0, 1000, 0);     /* 1秒静音间隔 */
}

/**
  * @brief  更新蜂鸣器状态
  * @note   处理音效队列，播放音效
  * @param  无
  * @retval 无
  */
void piezo_update(void)
{
  uint32_t current_time = HAL_GetTick();
  static piezo_tone_t current_tone = {0, 0, 0}; // 保存当前正在处理的音效
  
  // 处理当前状态
  switch (piezo_state) {
    case PIEZO_STATE_DELAYING:
      // 处理延迟状态
      if (current_time - state_start_time >= current_tone.delay) {
        // 延迟结束，进入播放状态
        if (current_tone.frequency > 0) {
          // 配置PWM频率
          if (current_tone.frequency != current_frequency) {
            tim_pwm_set_frequency(TIM1, TIM_CHANNEL_1, current_tone.frequency);
            current_frequency = current_tone.frequency;
          }
          // 启动PWM
          tim_pwm_start(TIM1, TIM_CHANNEL_1);
          // 进入播放状态
          piezo_state = PIEZO_STATE_PLAYING;
          state_start_time = current_time;
        } else {
          // 没有音效，进入空闲状态
          piezo_state = PIEZO_STATE_IDLE;
        }
      }
      break;
      
    case PIEZO_STATE_PLAYING:
      // 处理播放状态
      if (current_time - state_start_time >= current_tone.duration) {
        // 播放结束，停止PWM
        tim_pwm_stop(TIM1, TIM_CHANNEL_1);
        // 进入空闲状态
        piezo_state = PIEZO_STATE_IDLE;
      }
      break;
      
    case PIEZO_STATE_IDLE:
      // 空闲状态，检查队列
      if (!piezo_queue_is_empty()) {
        // 从队列中取出音效
        current_tone = piezo_queue_dequeue();
        
        if (current_tone.delay > 0) {
          // 需要延迟，进入延迟状态
          piezo_state = PIEZO_STATE_DELAYING;
          state_start_time = current_time;
        } else {
          // 直接播放
          if (current_tone.frequency != current_frequency) {
            // 频率改变时，重新配置PWM
            tim_pwm_set_frequency(TIM1, TIM_CHANNEL_1, current_tone.frequency);
            current_frequency = current_tone.frequency;
          }
          // 启动PWM
          tim_pwm_start(TIM1, TIM_CHANNEL_1);
          // 进入播放状态
          piezo_state = PIEZO_STATE_PLAYING;
          state_start_time = current_time;
        }
      }
      break;
      
    default:
      // 未知状态，进入空闲状态
      piezo_state = PIEZO_STATE_IDLE;
      break;
  }
}

/**
  * @brief  蜂鸣器测试播放
  * @note   处理音效队列，播放音效
  * @param  frequency: 音调频率（Hz）
  * @retval 无
  */
void piezo_test_play(uint32_t frequency)
{
	if(frequency>0)
	{
		tim_pwm_set_frequency(TIM1, TIM_CHANNEL_1, frequency);
		tim_pwm_start(TIM1, TIM_CHANNEL_1);
	} 
	else 
	{
		tim_pwm_stop(TIM1, TIM_CHANNEL_1);
	}
}
