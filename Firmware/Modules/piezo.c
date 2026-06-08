/**
  ******************************************************************************
  * @file    piezo.c
  * @brief   蜂鸣器控制模块实现 (合并bsp_tim)
  * @version 2.0
  * @note    本文件实现了蜂鸣器控制功能，通过TIM1的PWM输出驱动蜂鸣器产生声音。
  *          采用非阻塞队列方式处理音效播放，避免阻塞主循环。
  *
  *          队列状态机工作流程:
  *          1. piezo_play_tone()将音效(frequency, duration, delay)入队
  *          2. piezo_update()在主循环中被调用，根据当前状态处理:
  *             - IDLE(空闲): 检查队列，若非空则出队一个音效
  *               - 若delay>0: 进入DELAYING状态，等待delay时间
  *               - 若delay=0: 配置PWM频率并启动，进入PLAYING状态
  *             - DELAYING(延迟中): 等待delay时间结束后
  *               - 若frequency>0: 配置PWM频率并启动，进入PLAYING状态
  *               - 若frequency=0: 表示静音间隔，直接回到IDLE
  *             - PLAYING(播放中): 等待duration时间结束后停止PWM，回到IDLE
  *          3. 循环回到步骤2，直到队列为空
  *
  *          队列为环形缓冲区实现，大小为PIEZO_QUEUE_SIZE(10)。
  *
  *          TIM PWM驱动(bsp_tim)已合并为本文件的非静态函数，
  *          tim_pwm_*通过piezo.h对外声明，供main.c等外部模块使用。
  ******************************************************************************
  */

#include "piezo.h"
#include "py32f0xx_hal.h"
#include "py32f002b_hal_rcc.h"
#include <stdbool.h>

/* ==================== TIM PWM私有变量(原bsp_tim) ==================== */

static TIM_HandleTypeDef htim1 = {0};

/* ==================== TIM PWM函数实现(原bsp_tim) ==================== */

void tim_pwm_init(TIM_TypeDef* tim, uint32_t channel, uint32_t frequency, uint32_t duty_cycle)
{
  uint32_t timer_clock = HAL_RCC_GetPCLK1Freq();
  uint32_t period = (timer_clock / frequency) - 1;
  uint32_t pulse = (period * duty_cycle) / 100;

  if (tim == TIM1)
  {
    htim1.Instance = TIM1;
    htim1.Init.Prescaler = 0;
    htim1.Init.CounterMode = TIM_COUNTERMODE_UP;
    htim1.Init.Period = period;
    htim1.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
    htim1.Init.RepetitionCounter = 0;
    htim1.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
    HAL_TIM_Base_Init(&htim1);

    TIM_OC_InitTypeDef sConfigOC = {0};
    sConfigOC.OCMode = TIM_OCMODE_PWM1;
    sConfigOC.Pulse = pulse;
    sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
    sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
    HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, channel);
  }
}

void tim_pwm_deinit(void)
{
  HAL_TIM_Base_DeInit(&htim1);
}

void tim_pwm_start(TIM_TypeDef* tim, uint32_t channel)
{
  if (tim == TIM1)
  {
    HAL_TIM_PWM_Start(&htim1, channel);
  }
}

void tim_pwm_stop(TIM_TypeDef* tim, uint32_t channel)
{
  if (tim == TIM1)
  {
    HAL_TIM_PWM_Stop(&htim1, channel);
  }
}

void tim_pwm_set_frequency(TIM_TypeDef* tim, uint32_t channel, uint32_t frequency)
{
  if (tim == TIM1)
  {
    uint32_t timer_clock = HAL_RCC_GetPCLK1Freq();
    uint32_t period = (timer_clock / frequency) - 1;
    uint32_t pulse = period / 2;

    htim1.Init.Period = period;
    HAL_TIM_PWM_Init(&htim1);

    TIM_OC_InitTypeDef sConfigOC = {0};
    sConfigOC.OCMode = TIM_OCMODE_PWM1;
    sConfigOC.Pulse = pulse;
    sConfigOC.OCPolarity = TIM_OCPOLARITY_HIGH;
    sConfigOC.OCFastMode = TIM_OCFAST_DISABLE;
    HAL_TIM_PWM_ConfigChannel(&htim1, &sConfigOC, channel);
  }
}

/* ==================== 蜂鸣器私有定义 ==================== */

#define PIEZO_QUEUE_SIZE 10  /* 音效队列大小(环形缓冲区容量) */

/* 音效结构定义 */
typedef struct {
  uint32_t frequency;  /* 频率（Hz），0表示静音(用于间隔) */
  uint32_t duration;   /* 持续时间（ms），音效播放时长 */
  uint32_t delay;      /* 延迟时间（ms），播放前的等待时间 */
} piezo_tone_t;

/* 蜂鸣器状态机枚举 */
typedef enum {
  PIEZO_STATE_IDLE = 0,     /* 空闲状态: 未播放，等待队列中的新音效 */
  PIEZO_STATE_PLAYING = 1,  /* 播放状态: PWM正在输出，等待duration超时 */
  PIEZO_STATE_DELAYING = 2  /* 延迟状态: 等待delay时间后开始播放 */
} piezo_state_t;

/* ==================== 蜂鸣器私有变量 ==================== */

static piezo_tone_t tone_queue[PIEZO_QUEUE_SIZE];  /* 音效环形队列缓冲区 */
static uint8_t queue_head = 0;                     /* 队列头索引(出队位置) */
static uint8_t queue_tail = 0;                     /* 队列尾索引(入队位置) */
static uint8_t queue_count = 0;                    /* 队列中当前音效数量 */
static piezo_state_t piezo_state = PIEZO_STATE_IDLE; /* 蜂鸣器当前状态机状态 */
static uint32_t state_start_time = 0;              /* 当前状态开始的时间戳(ms) */
static uint32_t current_frequency = 0;             /* 当前PWM输出频率(Hz)，避免重复配置相同频率 */

/* ==================== 蜂鸣器私有函数原型 ==================== */

static uint8_t piezo_queue_is_empty(void);
static uint8_t piezo_queue_is_full(void);
static void piezo_queue_enqueue(piezo_tone_t tone);
static piezo_tone_t piezo_queue_dequeue(void);

/* ==================== 蜂鸣器公共函数实现 ==================== */

/**
  * @brief  初始化蜂鸣器模块
  * @note   初始化TIM1为PWM模式(4kHz, 50%占空比)，清空音效队列和状态。
  *         初始PWM频率为4kHz，后续播放时会根据音效频率动态调整。
  * @param  无
  * @retval 无
  */
void piezo_init(void)
{
  tim_pwm_init(TIM1,TIM_CHANNEL_1,4000,50);

  queue_head = 0;
  queue_tail = 0;
  queue_count = 0;
  piezo_state = PIEZO_STATE_IDLE;
  state_start_time = 0;
  current_frequency = 0;
}

/**
  * @brief  关闭蜂鸣器模块
  * @note   反初始化TIM1 PWM外设
  * @param  无
  * @retval 无
  */
void piezo_deinit(void){
	tim_pwm_deinit();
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
  * @brief  将音效加入队列(入队)
  * @note   环形缓冲区入队操作。若队列已满则丢弃新音效。
  * @param  tone: 音效结构体(frequency, duration, delay)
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
  * @brief  从队列中取出音效(出队)
  * @note   环形缓冲区出队操作。若队列为空则返回全零音效。
  * @param  无
  * @retval 音效结构体(frequency, duration, delay)，空队列时全为0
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
  * @note   将音效加入队列，非阻塞操作。实际播放在piezo_update()中完成。
  *         frequency=0表示静音间隔，用于分隔不同音效段。
  * @param  frequency: 音调频率（Hz），0=静音
  * @param  duration: 播放时长（ms）
  * @param  delay: 播放前的延迟时间（ms），用于音效间的间隔
  * @retval 无
  */
void piezo_play_tone(uint32_t frequency, uint32_t duration, uint32_t delay)
{
  piezo_tone_t tone = {frequency, duration, delay};
  piezo_queue_enqueue(tone);
}

/**
  * @brief  停止蜂鸣器
  * @note   立即停止当前正在播放的音效，停止PWM输出，并清空队列中所有待播放音效。
  * @param  无
  * @retval 无
  */
void piezo_stop(void)
{
  tim_pwm_stop(TIM1, TIM_CHANNEL_1);

  piezo_state = PIEZO_STATE_IDLE;
  state_start_time = 0;
  current_frequency = 0;

  queue_head = 0;
  queue_tail = 0;
  queue_count = 0;
}

/**
  * @brief  检查蜂鸣器是否正在播放
  * @note   当状态机非IDLE或队列非空时返回1(正在播放)。
  * @param  无
  * @retval 1: 正在播放或队列有待播放音效，0: 完全空闲
  */
uint8_t piezo_is_playing(void)
{
  return (piezo_state != PIEZO_STATE_IDLE) || !piezo_queue_is_empty();
}

/**
  * @brief  播放开始音效
  * @note   播放倒计时开始时的提示音效: 上升音调(1kHz->1.5kHz)，
  *         后跟1秒静音间隔，避免连续播放时音效叠加。
  *         若当前正在播放则跳过(不覆盖)。
  * @param  无
  * @retval 无
  */
void piezo_play_start_sound(void)
{
  if (piezo_is_playing()) {
    return;
  }
  piezo_play_tone(1000, 100, 0);  /* 1kHz，100ms */
  piezo_play_tone(1500, 100, 50); /* 1.5kHz，100ms，50ms延迟 */

  piezo_play_tone(0, 1000, 0);     /* 1秒静音间隔(frequency=0表示不发声) */
}

/**
  * @brief  播放结束音效
  * @note   播放倒计时结束时的提示音效: 下降音调(1.5kHz->1kHz->500Hz)，
  *         后跟1秒静音间隔。若当前正在播放则跳过。
  * @param  无
  * @retval 无
  */
void piezo_play_end_sound(void)
{
  if (piezo_is_playing()) {
    return;
  }
  piezo_play_tone(1500, 100, 0);  /* 1.5kHz，100ms */
  piezo_play_tone(1000, 100, 50);  /* 1kHz，100ms，50ms延迟 */
  piezo_play_tone(500, 100, 50);   /* 500Hz，100ms，50ms延迟 */

  piezo_play_tone(0, 1000, 0);     /* 1秒静音间隔 */
}

/**
  * @brief  播放停止音效
  * @note   播放倒计时停止时的提示音效: 下降音调(800Hz->600Hz)，
  *         后跟1秒静音间隔。若当前正在播放则跳过。
  * @param  无
  * @retval 无
  */
void piezo_play_stop_sound(void)
{
  if (piezo_is_playing()) {
    return;
  }
  piezo_play_tone(800, 100, 0);   /* 800Hz，100ms */
  piezo_play_tone(600, 100, 50);   /* 600Hz，100ms，50ms延迟 */

  piezo_play_tone(0, 1000, 0);     /* 1秒静音间隔 */
}

/**
 * @brief  播放动感警告音效
 * @note   播放有动感的警告音效: 先上升(800->1000->1200Hz)再下降(1000->800Hz)，
 *         形成起伏感。后跟1秒静音间隔。若当前正在播放则跳过。
 * @param  无
 * @retval 无
 */
void piezo_play_alert_sound(void)
{
  if (piezo_is_playing()) {
    return;
  }

  piezo_play_tone(800, 100, 0);    /* 800Hz，100ms */
  piezo_play_tone(1000, 100, 50);   /* 1000Hz，100ms，50ms延迟 */
  piezo_play_tone(1200, 100, 50);   /* 1200Hz，100ms，50ms延迟 */
  piezo_play_tone(1000, 100, 50);   /* 1000Hz，100ms，50ms延迟 */
  piezo_play_tone(800, 100, 50);    /* 800Hz，100ms，50ms延迟 */

  piezo_play_tone(0, 1000, 0);     /* 1秒静音间隔 */
}

/**
  * @brief  播放声音开启确认音效
  * @note   三连升调(800->1000->1200Hz)，清脆明快的"叮叮叮"上升音，
  *         提示用户声音已开启。若当前正在播放则跳过。
  * @param  无
  * @retval 无
  */
void piezo_play_sound_on_confirmation(void)
{
  if (piezo_is_playing()) {
    return;
  }

  piezo_play_tone(800, 80, 0);     /* 800Hz，80ms */
  piezo_play_tone(1000, 80, 60);   /* 1000Hz，80ms，60ms延迟 */
  piezo_play_tone(1200, 120, 60);  /* 1200Hz，120ms，60ms延迟 */

  piezo_play_tone(0, 800, 0);      /* 800ms静音间隔 */
}



/**
  * @brief  更新蜂鸣器状态机(主循环调用)
  * @note   处理音效队列，根据当前状态执行相应操作:
  *         - IDLE: 从队列取出音效，有延迟则进入DELAYING，否则直接播放进入PLAYING
  *         - DELAYING: 等待delay超时后，有频率则启动PWM进入PLAYING，否则回到IDLE(静音间隔)
  *         - PLAYING: 等待duration超时后停止PWM，回到IDLE
  *         频率优化: 仅当新频率与当前频率不同时才重新配置PWM，减少不必要的寄存器写入。
  * @param  无
  * @retval 无
  */
void piezo_update(void)
{
  uint32_t current_time = HAL_GetTick();
  static piezo_tone_t current_tone = {0, 0, 0};

  switch (piezo_state) {
    case PIEZO_STATE_DELAYING:
      if (current_time - state_start_time >= current_tone.delay) {
        if (current_tone.frequency > 0) {
          if (current_tone.frequency != current_frequency) {
            tim_pwm_set_frequency(TIM1, TIM_CHANNEL_1, current_tone.frequency);
            current_frequency = current_tone.frequency;
          }
          tim_pwm_start(TIM1, TIM_CHANNEL_1);
          piezo_state = PIEZO_STATE_PLAYING;
          state_start_time = current_time;
        } else {
          piezo_state = PIEZO_STATE_IDLE;
        }
      }
      break;

    case PIEZO_STATE_PLAYING:
      if (current_time - state_start_time >= current_tone.duration) {
        tim_pwm_stop(TIM1, TIM_CHANNEL_1);
        piezo_state = PIEZO_STATE_IDLE;
      }
      break;

    case PIEZO_STATE_IDLE:
      if (!piezo_queue_is_empty()) {
        current_tone = piezo_queue_dequeue();

        if (current_tone.delay > 0) {
          piezo_state = PIEZO_STATE_DELAYING;
          state_start_time = current_time;
        } else {
          if (current_tone.frequency != current_frequency) {
            tim_pwm_set_frequency(TIM1, TIM_CHANNEL_1, current_tone.frequency);
            current_frequency = current_tone.frequency;
          }
          tim_pwm_start(TIM1, TIM_CHANNEL_1);
          piezo_state = PIEZO_STATE_PLAYING;
          state_start_time = current_time;
        }
      }
      break;

    default:
      piezo_state = PIEZO_STATE_IDLE;
      break;
  }
}
