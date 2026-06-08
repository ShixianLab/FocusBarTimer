/**
  ******************************************************************************
  * @file    button.c
  * @brief   按键管理模块实现
  * @version 1.1
  * @date    2026-05-11
  * @note    本文件实现了按键扫描和事件处理功能。
  *          硬件平台: PY32F002B (Cortex-M0+)
  *          5个按键均配置为EXTI下降沿事件，用于从STOP模式唤醒MCU。
  *          主循环中通过轮询扫描检测短按/长按/双击事件。
  *          使用事件唤醒而非中断，避免EXTI线冲突问题。
  ******************************************************************************
  */

#include "button.h"

/**
 * @brief 按键模块私有变量
 */
static uint32_t button_last_press_time[NUM_BUTTON] = {0};     /* 每个按键最近一次按下的时间戳(ms)，用于消抖和长按判定 */
static uint32_t button_last_release_time[NUM_BUTTON] = {0};   /* 每个按键最近一次释放的时间戳(ms)，用于双击间隔判定 */
static bool button_pressed[NUM_BUTTON] = {false};             /* 每个按键当前是否处于按下状态(物理电平低)，true=按下 */
static bool button_long_press_detected[NUM_BUTTON] = {false}; /* 每个按键是否已检测到长按，防止长按释放后误判为短按 */
static bool button_click_detected[NUM_BUTTON] = {false};      /* 每个按键是否检测到第一次点击(等待判定双击)，用于双击检测状态机 */
static bool button_double_click_detected[NUM_BUTTON] = {false}; /* 每个按键是否已检测到双击(等待判定三击)，用于三击检测状态机 */
static button_callback_t button_callback = NULL;              /* 按键事件回调函数指针，由上层通过button_set_callback()注册 */
static uint16_t ButtonsPin[NUM_BUTTON] = {BUTTON01_PIN, BUTTON02_PIN, BUTTON03_PIN, BUTTON04_PIN, BUTTON05_PIN};     /* 按键引脚数组，索引对应按键ID */
static GPIO_TypeDef* ButtonsPort[NUM_BUTTON] = {BUTTON01_PORT, BUTTON02_PORT, BUTTON03_PORT, BUTTON04_PORT, BUTTON05_PORT}; /* 按键端口数组，索引对应按键ID */
static uint32_t button_init_time = 0;                         /* 按键模块初始化时间，用于开机防抖 */
static bool button_events_enabled = false;                    /* 按键事件使能标志，开机稳定后才使能 */
static bool multi_long_press_fired = false;                   /* 多键长按已触发标志，防止重复触发 */
#define BUTTON_POWER_ON_DELAY_MS 200                          /* 开机防抖延迟时间(ms) */

static void button_gpio_config(void);

/**
  * @brief  初始化按键模块
  * @note   配置GPIO为上拉输入+EXTI下降沿事件模式，清零所有按键状态。
  *         使用事件唤醒而非中断，避免EXTI线冲突问题。
  *         不清空button_callback，以便低功耗唤醒后重新初始化时保留已注册的回调。
  * @param  无
  * @retval 无
  */
void button_init(void)
{
	button_gpio_config();

  uint32_t current_time = HAL_GetTick();

  // 初始化按键状态，读取实际GPIO状态避免开机误触发
  for (uint8_t i = 0; i < NUM_BUTTON; i++) {
    button_last_press_time[i] = current_time;
    button_last_release_time[i] = 0;
    // 读取实际GPIO状态，避免开机时按键已按下导致误触发
    button_pressed[i] = (HAL_GPIO_ReadPin(ButtonsPort[i], ButtonsPin[i]) == BUTTON_STATE_PRESSED);
    // 如果开机时按键已按下，标记已检测到长按状态，避免误触发
    button_long_press_detected[i] = button_pressed[i];
    button_click_detected[i] = false;
    button_double_click_detected[i] = false;
  }

  // 注意：不清空 button_callback 和 button_events_enabled，
  // 低功耗唤醒后重新初始化时需保留已注册的回调和事件使能状态
}
/**
  * @brief  配置按键引脚
  * @note   所有按键配置为上拉输入+EXTI下降沿事件模式。
  *         EXTI事件用于从STOP低功耗模式唤醒MCU，实际按键事件检测在主循环轮询中完成。
  *         使用事件模式而非中断模式，避免EXTI线冲突问题，每个按键都能独立唤醒。
  * @param  无
  * @retval 无
  */
void button_gpio_config(void)
{
	__HAL_RCC_GPIOA_CLK_ENABLE();
	__HAL_RCC_GPIOB_CLK_ENABLE();
	__HAL_RCC_GPIOC_CLK_ENABLE();

  GPIO_InitTypeDef GPIO_InitStruct = {0};

  // 所有按钮都配置为下降沿事件模式，用于从STOP模式唤醒
  GPIO_InitStruct.Pull = GPIO_PULLUP;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
  GPIO_InitStruct.Mode = GPIO_MODE_EVT_FALLING;

  // 配置BUTTON01 (PB5) - EXTI5
  GPIO_InitStruct.Pin = BUTTON01_PIN;
	HAL_GPIO_Init(BUTTON01_PORT, &GPIO_InitStruct);

  // 配置BUTTON02 (PB7) - EXTI7
  GPIO_InitStruct.Pin = BUTTON02_PIN;
  HAL_GPIO_Init(BUTTON02_PORT, &GPIO_InitStruct);

  // 配置BUTTON03 (PC1) - EXTI1
  GPIO_InitStruct.Pin = BUTTON03_PIN;
	HAL_GPIO_Init(BUTTON03_PORT, &GPIO_InitStruct);

  // 配置BUTTON04 (PA7) - EXTI7
  GPIO_InitStruct.Pin = BUTTON04_PIN;
  HAL_GPIO_Init(BUTTON04_PORT, &GPIO_InitStruct);

  // 配置BUTTON05 (PA6) - EXTI6
  GPIO_InitStruct.Pin = BUTTON05_PIN;
  HAL_GPIO_Init(BUTTON05_PORT, &GPIO_InitStruct);

  // 使能SYSCFG时钟以配置EXTI事件
  __HAL_RCC_SYSCFG_CLK_ENABLE();
}

/**
  * @brief  按键扫描，更新按键状态并触发回调
  * @note   在主循环中周期性调用(建议10ms间隔)。
  *         按键检测状态机流程:
  *         1. 检测到低电平(按下):
  *            - 若之前未按下，且距上次按下超过消抖时间(20ms)，记录按下，进入按下状态
  *            - 若已按下且持续时间超过长按阈值(2000ms)，触发长按回调
  *         2. 检测到高电平(释放):
  *            - 若之前处于按下状态，且未检测到长按:
  *              - 若已有双击标记且间隔<双击时间(300ms)，触发三击回调
  *              - 若已有单击标记且间隔<双击时间(300ms)，标记双击，等待可能的三击
  *              - 否则标记第一次点击，等待可能的双击
  *            - 若已有双击标记且超过双击时间(300ms)，触发双击回调
  *            - 若已有单击标记且超过双击时间(300ms)，触发短按回调
  * @param  current_time: 当前系统时间戳(ms)，通常传入HAL_GetTick()
  * @retval 无
  */
void button_update(uint32_t current_time)
{
  // 开机防抖：初始化后一段时间内或事件未使能时，忽略所有按键事件
  if (!button_events_enabled || current_time - button_init_time < BUTTON_POWER_ON_DELAY_MS) {
    return;
  }

	for (uint8_t i = 0; i < NUM_BUTTON; i++) {
    // 扫描按键
		if (HAL_GPIO_ReadPin(ButtonsPort[i], ButtonsPin[i]) == BUTTON_STATE_PRESSED)
		{
			if (!button_pressed[i])
			{
				// 按键按下，立即记录时间
				// 消抖: 两次按下间隔必须大于BUTTON_DEBOUNCE_TIME(20ms)，否则忽略
				if (current_time - button_last_press_time[i] > BUTTON_DEBOUNCE_TIME)
				{
					button_pressed[i] = true;
					button_last_press_time[i] = current_time;
					button_long_press_detected[i] = false;
				}
			}
			else if (!button_long_press_detected[i] && (current_time - button_last_press_time[i] > BUTTON_LONG_PRESS_TIME))
			{
				uint8_t pressed_count = 0;
				uint8_t long_count = 0;
				for (uint8_t j = 0; j < NUM_BUTTON; j++) {
					if (button_pressed[j]) {
						pressed_count++;
						if (current_time - button_last_press_time[j] > BUTTON_LONG_PRESS_TIME) {
							long_count++;
						}
					}
				}

				if (pressed_count >= 2 && !multi_long_press_fired) {
					if (long_count >= 2) {
						multi_long_press_fired = true;
						for (uint8_t j = 0; j < NUM_BUTTON; j++) {
							if (button_pressed[j]) {
								button_long_press_detected[j] = true;
								button_click_detected[j] = false;
								button_double_click_detected[j] = false;
							}
						}
						if (button_callback != NULL) {
							button_callback(i, BUTTON_TYPE_MULTI_LONG_PRESS);
						}
					} else {
						button_long_press_detected[i] = true;
					}
				} else if (!multi_long_press_fired) {
					button_long_press_detected[i] = true;
					button_click_detected[i] = false;
					button_double_click_detected[i] = false;
					if (button_callback != NULL) {
						button_callback(i, BUTTON_TYPE_LONG_PRESS);
					}
				} else {
					button_long_press_detected[i] = true;
				}
			}
		}
		else
		{
			if (button_pressed[i])
			{
				// 按键释放
				button_pressed[i] = false;

				if (!button_long_press_detected[i])
				{
					// 短按或单击（非长按的释放）
					if (button_double_click_detected[i] && (current_time - button_last_release_time[i] < BUTTON_DOUBLE_CLICK_TIME))
					{
						// 检测到三击: 双击后，在BUTTON_DOUBLE_CLICK_TIME(300ms)内再次点击
						if (button_callback != NULL) {
							button_callback(i, BUTTON_TYPE_TRIPLE_CLICK);
						}
						button_click_detected[i] = false;
						button_double_click_detected[i] = false;
					}
					else if (button_click_detected[i] && (current_time - button_last_release_time[i] < BUTTON_DOUBLE_CLICK_TIME))
					{
						// 检测到双击: 第一次点击后，在BUTTON_DOUBLE_CLICK_TIME(300ms)内再次点击
						// 标记双击但不立即触发回调，等待可能的三击
						button_double_click_detected[i] = true;
						button_last_release_time[i] = current_time;
					}
					else
					{
						// 第一次点击，等待可能的双击
						button_click_detected[i] = true;
						button_double_click_detected[i] = false;
						button_last_release_time[i] = current_time;
					}
				}
				button_long_press_detected[i] = false;
			}
			else if (button_double_click_detected[i] && (current_time - button_last_release_time[i] > BUTTON_DOUBLE_CLICK_TIME))
			{
				// 双击超时，确定为双击(非三击): 距第二次点击释放已超过BUTTON_DOUBLE_CLICK_TIME(300ms)
				if (button_callback != NULL) {
					button_callback(i, BUTTON_TYPE_DOUBLE_CLICK);
				}
				button_click_detected[i] = false;
				button_double_click_detected[i] = false;
			}
			else if (button_click_detected[i] && !button_double_click_detected[i] && (current_time - button_last_release_time[i] > BUTTON_DOUBLE_CLICK_TIME))
			{
				// 单击超时，确定为单击: 距第一次点击释放已超过BUTTON_DOUBLE_CLICK_TIME(300ms)
				if (button_callback != NULL) {
					button_callback(i, BUTTON_TYPE_SHORT_PRESS);
				}
				button_click_detected[i] = false;
			}
		}
  }

  {
    uint8_t count = 0;
    for (uint8_t i = 0; i < NUM_BUTTON; i++) {
      if (button_pressed[i]) count++;
    }
    if (count < 2) {
      multi_long_press_fired = false;
    }
  }
}

/**
  * @brief  设置按键事件回调函数
  * @note   回调函数原型: void callback(uint8_t button_id, uint8_t button_type)
  *         button_id: 按键索引(0-4)
  *         button_type: BUTTON_TYPE_SHORT_PRESS / BUTTON_TYPE_LONG_PRESS / BUTTON_TYPE_DOUBLE_CLICK
  * @param  callback: 回调函数指针，传入NULL可取消回调
  * @retval 无
  */
void button_set_callback(button_callback_t callback)
{
  button_callback = callback;
}

/**
  * @brief  获取按键当前按下状态
  * @note   返回按键物理电平状态，不做消抖处理
  * @param  button_id: 按键ID(0-4)，对应BUTTON01~BUTTON05
  * @retval true: 按键按下(低电平)，false: 按键未按下或ID无效
  */
bool button_is_pressed(uint8_t button_id)
{
  if (button_id < NUM_BUTTON) {
    return button_pressed[button_id];
  }
  return false;
}

uint8_t button_get_pressed_count(void)
{
  uint8_t count = 0;
  for (uint8_t i = 0; i < NUM_BUTTON; i++) {
    if (button_pressed[i]) count++;
  }
  return count;
}

/**
  * @brief  使能按键事件处理
  * @note   开机稳定后由 main() 调用，在此之前所有按键事件被忽略。
  *         解决上电瞬间 GPIO 不稳定导致的误触发问题。
  * @param  无
  * @retval 无
  */
void button_enable_events(void)
{
  button_init_time = HAL_GetTick();
  button_events_enabled = true;
}
