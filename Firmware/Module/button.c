/**
  ******************************************************************************
  * @file    button.c
  * @brief   按键管理模块实现
  * @version 1.0
  * @date    2026-03-03
  * @note    本文件实现了按键扫描和事件处理功能
  ******************************************************************************
  */

#include "button.h"
#include "py32f0xx_hal.h"

// 按键状态
static uint32_t button_last_press_time[NUM_BUTTON] = {0};
static bool button_pressed[NUM_BUTTON] = {false};
static bool button_long_press_detected[NUM_BUTTON] = {false};
static button_callback_t button_callback = NULL;
static uint16_t ButtonsPin[NUM_BUTTON] = {BUTTON01_PIN,BUTTON02_PIN,BUTTON03_PIN,BUTTON04_PIN,BUTTON05_PIN};
static GPIO_TypeDef* ButtonsPort[NUM_BUTTON] = {BUTTON01_PORT,BUTTON02_PORT,BUTTON03_PORT,BUTTON04_PORT,BUTTON05_PORT};

static void button_gpio_config(void);

/**
  * @brief  初始化按键模块
  * @param  无
  * @retval 无
  */
void button_init(void)
{
	button_gpio_config();
	
  // 初始化按键状态
  for (uint8_t i = 0; i < NUM_BUTTON; i++) {
    button_last_press_time[i] = 0;
    button_pressed[i] = false;
    button_long_press_detected[i] = false;
  }
  
  // 初始化回调函数
  button_callback = NULL;
}
/**
  * @brief  配置按键引脚
  * @param  无
  * @retval 无
  */
void button_gpio_config(void)
{
	__HAL_RCC_GPIOA_CLK_ENABLE();
	__HAL_RCC_GPIOB_CLK_ENABLE();
	
  GPIO_InitTypeDef gpioinitstruct;

  gpioinitstruct.Pin = BUTTON01_PIN | BUTTON02_PIN | BUTTON03_PIN | BUTTON04_PIN;
  gpioinitstruct.Pull = GPIO_NOPULL;
  gpioinitstruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
  /* Configure Button pin as input */
  gpioinitstruct.Mode = GPIO_MODE_INPUT;
	HAL_GPIO_Init(BUTTON01_PORT, &gpioinitstruct);
	
	gpioinitstruct.Pin = BUTTON05_PIN;
  gpioinitstruct.Pull = GPIO_NOPULL;
  gpioinitstruct.Speed = GPIO_SPEED_FREQ_MEDIUM;
  /* Configure Button pin as input */
  gpioinitstruct.Mode = GPIO_MODE_INPUT;
	HAL_GPIO_Init(BUTTON05_PORT, &gpioinitstruct);
}

/**
  * @brief  按键扫描，更新按键状态
  * @param  无
  * @retval 无
  */
void button_update(void)
{
  uint32_t current_time = HAL_GetTick();
	
	for (uint8_t i = 0; i < NUM_BUTTON; i++) {
    // 扫描按键
		if (HAL_GPIO_ReadPin(ButtonsPort[i], ButtonsPin[i]) == BUTTON_STATE_PRESSED)
		{
			if (!button_pressed[i] && (current_time - button_last_press_time[i] > BUTTON_DEBOUNCE_TIME))
			{
				button_pressed[i] = true;
				button_last_press_time[i] = current_time;
				button_long_press_detected[i] = false;
			}
			else if (button_pressed[i] && !button_long_press_detected[i] && (current_time - button_last_press_time[i] > BUTTON_LONG_PRESS_TIME))
			{
				// 检测到长按
				button_long_press_detected[i] = true;
				if (button_callback != NULL) {
					button_callback(i, BUTTON_TYPE_LONG_PRESS);
				}
			}
		}
		else
		{
			if (button_pressed[i] && !button_long_press_detected[i])
			{
				// 检测到短按
				if (button_callback != NULL) {
					button_callback(i, BUTTON_TYPE_SHORT_PRESS);
				}
			}
			button_pressed[i] = false;
			button_long_press_detected[i] = false;
		}
  }
}

/**
  * @brief  设置按键按下回调函数
  * @param  callback: 回调函数指针
  * @retval 无
  */
void button_set_callback(button_callback_t callback)
{
  button_callback = callback;
}

/**
  * @brief  获取按键状态
  * @param  button_id: 按键ID
  * @retval true: 按键按下，false: 按键未按下
  */
bool button_is_pressed(uint8_t button_id)
{
  if (button_id < NUM_BUTTON) {
    return button_pressed[button_id];
  }
  return false;
}

/**
  * @brief  获取指定按键状态
  * @param  pin: 按键引脚
  * @param  port: 按键端口
  * @retval 按键状态：BUTTON_STATE_PRESSED 或 BUTTON_STATE_RELEASED
  */
uint8_t button_get_state(uint16_t pin, GPIO_TypeDef* port)
{
  return HAL_GPIO_ReadPin(port, pin);
}
