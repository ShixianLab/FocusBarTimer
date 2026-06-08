/**
  ******************************************************************************
  * @file    button.h
  * @brief   按键管理模块头文件
  * @version 1.1
  * @date    2026-05-11
  * @note    本文件定义了按键管理相关的函数和常量。
  *          硬件平台: PY32F002B (Cortex-M0+)
  *
  *          引脚映射关系:
  *          | 按键编号    | 索引 | 引脚  | 端口 | EXTI线   | 唤醒方式     |
  *          |------------|------|-------|------|----------|-------------|
  *          | BUTTON01   |  0   | PB5   | GPIOB| EXTI5    | 事件唤醒    |
  *          | BUTTON02   |  1   | PB7   | GPIOB| EXTI7    | 事件唤醒    |
  *          | BUTTON03   |  2   | PC1   | GPIOC| EXTI1    | 事件唤醒    |
  *          | BUTTON04   |  3   | PA7   | GPIOA| EXTI7    | 事件唤醒    |
  *          | BUTTON05   |  4   | PA6   | GPIOA| EXTI6    | 事件唤醒    |
  *
  *          所有按键硬件上拉，按下时拉低到地(低电平有效)。
  *          EXTI下降沿事件用于STOP模式唤醒，主循环轮询检测按键事件。
  *          使用事件唤醒而非中断，避免EXTI线冲突问题。
  ******************************************************************************
  */

#ifndef BUTTON_H
#define BUTTON_H

#include <stdint.h>
#include <stdbool.h>
#include "py32f0xx_hal.h"

/**
 * @brief 按键物理电平状态定义
 * @note  按键硬件上拉，按下时GPIO读数为低电平(GPIO_PIN_RESET)
 */
#define BUTTON_STATE_PRESSED        GPIO_PIN_RESET   /**< 按键按下状态(低电平) */
#define BUTTON_STATE_RELEASED       GPIO_PIN_SET     /**< 按键释放状态(高电平) */

/**
 * @brief 按键事件类型定义
 */
#define BUTTON_TYPE_SHORT_PRESS      0   /**< 短按事件: 按下后释放，且无双击/三击跟随 */
#define BUTTON_TYPE_LONG_PRESS       1   /**< 长按事件: 按下持续时间超过2秒 */
#define BUTTON_TYPE_DOUBLE_CLICK     2   /**< 双击事件: 短按后300ms内再次短按 */
#define BUTTON_TYPE_TRIPLE_CLICK     3   /**< 三击事件: 双击后300ms内再次短按 */
#define BUTTON_TYPE_MULTI_LONG_PRESS 4   /**< 多键长按事件: ≥2个按键同时长按超过2秒 */

/**
 * @brief 按键总数
 */
#define NUM_BUTTON 5

#define BUTTON_DEBOUNCE_TIME      20
#define BUTTON_SHORT_PRESS_TIME   100
#define BUTTON_LONG_PRESS_TIME    2000
#define BUTTON_DOUBLE_CLICK_TIME  300

/**
 * @name BUTTON01 按键定义
 * @note 引脚: PB5, EXTI线5, 中断向量EXTI4_15
 * @{
 */
#define BUTTON01_INDEX 0             /**< BUTTON01在按键数组中的索引 */
#define BUTTON01_PIN                GPIO_PIN_5   /**< BUTTON01引脚号 */
#define BUTTON01_PORT               GPIOB        /**< BUTTON01端口 */
/** @} */

/**
 * @name BUTTON02 按键定义
 * @note 引脚: PB7, EXTI线7, 事件唤醒
 * @{
 */
#define BUTTON02_INDEX 1             /**< BUTTON02在按键数组中的索引 */
#define BUTTON02_PIN                GPIO_PIN_7   /**< BUTTON02引脚号 */
#define BUTTON02_PORT               GPIOB        /**< BUTTON02端口 */
/** @} */

/**
 * @name BUTTON03 按键定义
 * @note 引脚: PC1, EXTI线1, 中断向量EXTI0_1
 * @{
 */
#define BUTTON03_INDEX 2             /**< BUTTON03在按键数组中的索引 */
#define BUTTON03_PIN                GPIO_PIN_1   /**< BUTTON03引脚号 */
#define BUTTON03_PORT               GPIOC        /**< BUTTON03端口 */
/** @} */

/**
 * @name BUTTON04 按键定义
 * @note 引脚: PA7, EXTI线7, 中断向量EXTI4_15
 * @{
 */
#define BUTTON04_INDEX 3             /**< BUTTON04在按键数组中的索引 */
#define BUTTON04_PIN                GPIO_PIN_7   /**< BUTTON04引脚号 */
#define BUTTON04_PORT               GPIOA        /**< BUTTON04端口 */
/** @} */

/**
 * @name BUTTON05 按键定义
 * @note 引脚: PA6, EXTI线6, 中断向量EXTI4_15
 * @{
 */
#define BUTTON05_INDEX 4             /**< BUTTON05在按键数组中的索引 */
#define BUTTON05_PIN                GPIO_PIN_6   /**< BUTTON05引脚号 */
#define BUTTON05_PORT               GPIOA        /**< BUTTON05端口 */
/** @} */



/**
 * @brief 按键事件回调函数类型
 * @note  回调函数在button_update()中被调用，参数含义:
 *        - button_id: 触发事件的按键索引(0~4)，对应BUTTON01~BUTTON05
 *        - button_type: 事件类型，BUTTON_TYPE_SHORT_PRESS / LONG_PRESS / DOUBLE_CLICK / TRIPLE_CLICK
 */
typedef void (*button_callback_t)(uint8_t button_id, uint8_t button_type);

/**
 * @brief  初始化按键模块
 * @note   配置5个按键GPIO为上拉输入+EXTI下降沿中断模式，清零所有按键状态。
 *         不会清空已注册的回调函数，以支持低功耗唤醒后重新初始化。
 * @param  无
 * @retval 无
 */
void button_init(void);

/**
 * @brief  更新按键状态，扫描并检测按键事件
 * @note   在主循环中周期性调用(建议10ms间隔)。内部实现消抖(20ms)、
 *         长按检测(2s)和双击检测(300ms间隔)的状态机。
 *         检测到事件时会调用通过button_set_callback()注册的回调函数。
 * @param  current_time: 当前系统时间戳(ms)，通常传入HAL_GetTick()
 * @retval 无
 */
void button_update(uint32_t current_time);

/**
 * @brief  设置按键事件回调函数
 * @note   注册回调后，button_update()检测到短按/长按/双击事件时会自动调用。
 *         传入NULL可取消回调。
 * @param  callback: 回调函数指针，原型 void callback(uint8_t button_id, uint8_t button_type)
 * @retval 无
 */
void button_set_callback(button_callback_t callback);

/**
 * @brief  获取按键当前按下状态(经过消抖)
 * @note   返回button_update()维护的按键状态，非直接GPIO读取
 * @param  button_id: 按键ID(0-4)
 * @retval true: 按键按下, false: 按键未按下或ID越界
 */
bool button_is_pressed(uint8_t button_id);

/**
 * @brief  使能按键事件处理
 * @note   开机稳定后由 main() 调用，在此之前所有按键事件被忽略
 * @param  无
 * @retval 无
 */
void button_enable_events(void);

/**
 * @brief  获取当前处于按下状态的按键数量
 * @note   用于自动专注模式的松手检测：按键数<2时自动退出
 * @param  无
 * @retval 当前按下的按键数量(0~NUM_BUTTON)
 */
uint8_t button_get_pressed_count(void);

/**
 * @brief  将物理按键索引转换为逻辑按键索引
 * @note   物理引脚映射(硬件固定):
 *         物理索引0=PB5(BUTTON01), 1=PB7(BUTTON02), 2=PC1(BUTTON03),
 *         物理索引3=PA7(BUTTON04), 4=PA6(BUTTON05)
 *
 *         实际物理布局(从左到右): PA6(4) PA7(3) PC1(2) PB7(1) PB5(0)
 *         期望逻辑布局(从左到右): 索引0  索引1  索引2  索引3  索引4
 *
 *         映射公式: logical = NUM_BUTTON - 1 - physical
 *         例: 物理索引4(PA6,最左侧) → 逻辑索引0(5分钟,最短时长)
 *             物理索引0(PB5,最右侧) → 逻辑索引4(30分钟,最长时长)
 *
 * @param  physical_id 物理按键索引(0~NUM_BUTTON-1)
 * @retval 逻辑按键索引(0~NUM_BUTTON-1)，越界返回0xFF
 */
static inline uint8_t button_physical_to_logical(uint8_t physical_id)
{
    if (physical_id >= NUM_BUTTON) return 0xFF;
    return (uint8_t)(NUM_BUTTON - 1 - physical_id);
}

#endif /* BUTTON_H */
