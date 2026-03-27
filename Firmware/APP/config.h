/**
  ******************************************************************************
  * @file    config.h
  * @brief   系统配置文件 - 集中管理所有系统参数
  * @version 1.0
  * @date    2026-03-04
  ******************************************************************************
  */

#ifndef CONFIG_H
#define CONFIG_H

/* System Configuration */
#define SYSTEM_NAME "FocusBarTimer"      // 系统名称
#define SYSTEM_VERSION "1.0.0"           // 系统版本号

/* Timer Configuration */
#define TIMER_DURATION_BUTTON0 	5         // 按钮0对应的定时器时长（分钟）
#define TIMER_DURATION_BUTTON1 	15        // 按钮1对应的定时器时长（分钟）
#define TIMER_DURATION_BUTTON2 	30        // 按钮2对应的定时器时长（分钟）
#define TIMER_DURATION_BUTTON3 	45        // 按钮3对应的定时器时长（分钟）
#define TIMER_DURATION_BUTTON4 	60        // 按钮4对应的定时器时长（分钟）
#define PREPARING_DURATION 			1200      // 准备状态时长（2秒）
#define GRACE_PERIOD_DURATION 	30000     // 宽限期时长（30秒）
#define ALERT_DURATION 					60000     // 告警持续时间（60秒）

/* Time Slice Configuration */
#define TASK_COUNT 5                     // 任务数量
#define TASK_INTERVAL_MS 10              // 任务间隔（毫秒）
#define BATTERY_UPDATE_INTERVAL_MS 3000  // 电池更新间隔（3秒）

/* Task ID Configuration */
typedef enum {
    TASK_BUTTON_SCAN,       // 按键扫描
    TASK_TIMER_UPDATE,      // 定时器更新
    TASK_LED_UPDATE,        // LED更新
    TASK_PIEZO_UPDATE,      // 蜂鸣器更新
    TASK_BATTERY_UPDATE     // 电池状态更新
} task_id_t;

#endif /* CONFIG_H */