/**
  ******************************************************************************
  * @file    led.h
  * @brief   LED控制系统头文件 - 用于番茄钟定时器
  * @version 4.0
  * @date    2026-03-04
  ******************************************************************************
  */

#ifndef LED_H
#define LED_H

#include <stdbool.h>
#include <stdint.h>
#include "config.h"

// LED效果类型
typedef enum {
  LED_EFFECT_NONE, 			// 无效果
  LED_EFFECT_BREATHING,	// 呼吸
  LED_EFFECT_PULSING,		// 爆闪
  LED_EFFECT_COUNT
} led_effect_type_t;

// 预定义LED颜色，GRB格式（不是RGB）
#define LED_COLOR_OFF    0x000000  // 黑色（LED关闭）
#define LED_COLOR_RED    0x00FF00  // 红色
#define LED_COLOR_GREEN  0xFF0000  // 绿色
#define LED_COLOR_BLUE   0x0000FF  // 蓝色
#define LED_COLOR_YELLOW 0xFFFF00  // 黄色
#define LED_COLOR_CYAN   0xFF00FF  // 青色（绿色+蓝色）
#define LED_COLOR_WHITE  0xFFFFFF  // 白色
#define LED_COLOR_ORANGE 0xFF8000  // 橙色

// LED系统初始化和控制函数
/**
 * @brief 初始化LED控制系统
 * 
 * 初始化LED驱动并设置必要的外设。
 */
void led_init(void);

/**
 * @brief 设置所有LED为相同颜色
 * 
 * @param color 颜色值，GRB格式 (0x00RRGGBB)
 */
void led_set_color(uint32_t color);

/**
 * @brief 设置单个LED颜色
 * 
 * @param led_index LED索引 (0-9)
 * @param color 颜色值，GRB格式
 */
void led_set_led_color(uint8_t led_index, uint32_t color);

/**
 * @brief 设置所有LED亮度
 * 
 * @param intensity 亮度值 (0.0 到 1.0)
 */
void led_set_intensity(float intensity);

/**
 * @brief 清除所有LED并重置特效状态
 * 
 * 关闭所有LED，将它们设置为黑色，并重置所有特效的内部状态变量。
 */
void led_clear_all(void);

/**
 * @brief 使用当前缓冲区值更新LED
 * 
 * 此函数将当前LED缓冲区发送到硬件，一次性更新所有LED。
 */
void led_update(void);

/**
 * @brief 执行呼吸灯效果
 * 
 * 使所有LED产生呼吸灯效果，亮度逐渐变化。
 * 
 * @param reset 是否重置效果状态
 */
void led_do_breathing(bool reset);

/**
 * @brief 执行脉冲效果
 * 
 * 使所有LED产生脉冲效果，亮度随时间正弦变化。
 * 
 * @param reset 是否重置效果状态
 */
void led_do_pulsing(bool reset);

/**
 * @brief 执行倒计时渐变效果
 * 
 * 根据进度值从右到左点亮LED，并应用颜色渐变效果。
 * 
 * @param progress 进度值，从0.0（无LED）到1.0（所有10个LED）
 */
void led_do_countdown(float progress);

/**
 * @brief 执行2Hz闪烁效果
 * 
 * 根据进度值计算颜色渐变（0%红色到100%绿色），并实现2Hz的闪烁效果。
 * 
 * @param progress 进度值，从0.0（红色）到1.0（绿色）
 */
void led_do_blinking(float progress);

#endif // LED_H
