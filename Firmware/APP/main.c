/**
  ******************************************************************************
  * @file    main.c
  * @brief   主程序 - 时间片+状态机架构
  * @version 1.0
  * @date    2026-03-03
  * @note    主程序
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/

/* Private includes ----------------------------------------------------------*/
#include "config.h"
#include "led.h"
#include "timer.h"
#include "piezo.h"
#include "battery.h"
#include "button.h"
#include "py32f0xx_hal.h"

/* Private definitions --------------------------------------------------------*/
/* Private user code ---------------------------------------------------------*/
/* Private variables ---------------------------------------------------------*/
// 任务执行时间戳
static uint32_t task_timestamps[TASK_COUNT] = {0};
// 系统变量
static uint32_t system_tick = 0;
// 定时器时长（毫秒）映射到按钮索引
static const uint32_t timer_durations[NUM_BUTTON] = {
    TIMER_DURATION_BUTTON0 * 60 * 1000,   // 按钮0对应的定时器时长
    TIMER_DURATION_BUTTON1 * 60 * 1000, 	// 按钮1对应的定时器时长
    TIMER_DURATION_BUTTON2 * 60 * 1000, 	// 按钮2对应的定时器时长
    TIMER_DURATION_BUTTON3 * 60 * 1000, 	// 按钮3对应的定时器时长
    TIMER_DURATION_BUTTON4 * 60 * 1000  	// 按钮4对应的定时器时长
};

/* Private function prototypes -----------------------------------------------*/
// 按键回调函数
static void button_callback(uint8_t button_id, uint8_t button_type);
// 定时器事件回调函数
static void timer_event_callback(timer_state_t state);
// 时间片任务函数
static void task_button_scan(void);
static void task_timer_update(void);
static void task_battery_update(void);
static void task_led_update(void);
static void task_piezo_update(void);
// 系统函数
void system_update(void);

/**
  * @brief  应用程序入口点
  * @retval int
  */
int main(void)
{
  HAL_Init();
  
  /* 初始化所有配置的外设 */
  button_init();
  led_init();
  piezo_init();
  timer_init();
  battery_init();
  
  // 开机自检 
  for (uint8_t i = 0; i < 3; i++) { // 开机自检闪烁3次
		led_set_intensity(1.0f); //设置亮度为最大
    led_set_color(LED_COLOR_GREEN>>(8*i));
    led_update();
		piezo_test_play(3600 + (i * 400)); // 播放声音
    // 延时
    HAL_Delay(300); // 闪烁间隔300毫秒
    
    // 熄灭LED
    led_clear_all();
		led_update();
		piezo_test_play(0); // 停止播放声音
    HAL_Delay(300); // 闪烁间隔300毫秒
  }
  
  // 关闭所有LED
  led_clear_all();
  piezo_stop();

  // 初始化时间片任务
  for (uint8_t i = 0; i < TASK_COUNT; i++) {
    task_timestamps[i] = 0;
  }
  
  // 初始化系统变量
  system_tick = 0;
  
  // 设置按键回调
  button_set_callback(button_callback);
  
  // 设置定时器事件回调
  timer_set_event_callback(timer_event_callback);

  /* 无限循环 */
  while (1)
  {
    // 更新系统
    system_update();
    
    // 短暂延时，避免CPU占用过高
    HAL_Delay(1);
  }
}

/**
  * @brief  错误处理函数
  * @retval None
  */
void Error_Handler(void)
{
  /* 用户可以添加自己的实现来报告HAL错误返回状态 */
  __disable_irq();
  while (1)
  {
  }
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  报告源文件名和源行号
  *         其中assert_param错误发生。
  * @param  file: 指向源文件名的指针
  * @param  line: assert_param错误行源号
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* 用户可以添加自己的实现来报告文件名和行号，
     例如: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
}
#endif /* USE_FULL_ASSERT */

/* Private functions ---------------------------------------------------------*/


/**
  * @brief  更新系统
  * @param  无
  * @retval 无
  */
void system_update(void)
{
  // 更新系统 tick
  system_tick = HAL_GetTick();
  
  // 执行时间片任务
  if (system_tick - task_timestamps[TASK_BUTTON_SCAN] >= TASK_INTERVAL_MS) {
    task_timestamps[TASK_BUTTON_SCAN] = system_tick;
    task_button_scan();
  }
  
  if (system_tick - task_timestamps[TASK_TIMER_UPDATE] >= TASK_INTERVAL_MS) {
    task_timestamps[TASK_TIMER_UPDATE] = system_tick;
    task_timer_update();
  }
  
  if (system_tick - task_timestamps[TASK_LED_UPDATE] >= TASK_INTERVAL_MS) {
    task_timestamps[TASK_LED_UPDATE] = system_tick;
    task_led_update();
  }
  
  if (system_tick - task_timestamps[TASK_PIEZO_UPDATE] >= TASK_INTERVAL_MS) {
    task_timestamps[TASK_PIEZO_UPDATE] = system_tick;
    task_piezo_update();
  }
  
  if (system_tick - task_timestamps[TASK_BATTERY_UPDATE] >= BATTERY_UPDATE_INTERVAL_MS) {
    task_timestamps[TASK_BATTERY_UPDATE] = system_tick;
    task_battery_update();
  }
}

/* 按键扫描任务 -----------------------------------------------------------*/
static void task_button_scan(void)
{
  // 更新按键状态
  button_update();
}

/* 定时器更新任务 -----------------------------------------------------------*/
static void task_timer_update(void)
{
  timer_update();
  
  // 获取定时器状态和进度
  timer_state_t timer_state = timer_get_state();
  float progress = timer_get_progress();
  
  // 根据定时器状态直接调用相应的特效函数
  switch (timer_state) {
    case TIMER_STATE_PREPARING:
      led_do_blinking(battery_get_level());
      break;
    case TIMER_STATE_RUNNING:
      // 执行倒计时效果
      led_do_countdown(progress);
      break;
    case TIMER_STATE_GRACE_PERIOD:
      // 执行呼吸灯效果
      led_do_breathing(false);
      break;
    case TIMER_STATE_ALERTING:
      // 执行脉冲效果
      led_do_pulsing(false);
      // 播放动感警告音效
      piezo_play_alert_sound();
      break;
    case TIMER_STATE_IDLE:
    default:
      // 空闲状态，关闭所有LED
      led_clear_all();
      piezo_stop();
      break;
  }
}

/* 电池更新任务，检查电池电量，若低电压，且是限制状态时，提醒 -----------------------------------------------------------*/
static void task_battery_update(void)
{
  battery_update();
}

/* LED显示更新任务 -----------------------------------------------------------*/
static void task_led_update(void)
{
  // 统一更新硬件
  led_update();
}

/* 蜂鸣器更新任务 -----------------------------------------------------------*/
static void task_piezo_update(void)
{
  // 更新蜂鸣器状态，处理音效队列
  piezo_update();
}

/**
  * @brief  按键回调函数
  * @param  button_id: 按键ID
  * @retval 无
  */
static void button_callback(uint8_t button_id, uint8_t button_type)
{
  // 处理按钮事件
  if (button_id < NUM_BUTTON) {
    timer_state_t timer_state = timer_get_state();
    
    if (timer_state == TIMER_STATE_IDLE) {
      // 空闲状态下，短按或长按都可以启动定时器
      timer_start(timer_durations[button_id]);
    } else if(timer_state == TIMER_STATE_RUNNING) {
      // 非空闲状态下，需要长按才能停止定时器
      if (button_type == BUTTON_TYPE_LONG_PRESS) {
        timer_stop();
      }
    } else {
			timer_stop();
		}
  }
}

/**
  * @brief  定时器事件回调函数
  * @param  state: 定时器状态
  * @retval 无
  */
static void timer_event_callback(timer_state_t state)
{
  // 定时器状态变化回调

  // 清空音效队列，确保开始音效能够完整播放
  piezo_stop();
  // 清除所有LED并重置特效状态
  led_clear_all();
}
