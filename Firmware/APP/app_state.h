/**
  ******************************************************************************
  * @file    app_state.h
  * @brief   应用共享状态管理模块 - 提供全局状态的读写接口
  * @note    将原 main.c 中的 static 状态变量提取为模块级变量，
  *          通过 getter/setter 访问，确保状态访问的可控性和一致性。
  *          Keil AC6 编译器会内联简单函数，零运行时开销。
  *
  *          枚举类型(P4.2: 从config.h迁移):
  *          - system_mode_t: 系统顶层运行模式
  *          - focus_phase_t: 专注模式内部阶段
  *          - setting_phase_t: 设置模式子状态
  *
  *          合并内容(P4.3):
  *          - config.h: 系统常量宏定义
  *          - settings.h: Flash持久化设置结构体与接口
  *          - bsp_flash.h: flash_status_t 枚举
  *
  *          变更记录(v3.4):
  *          - 新增 AUTO_FOCUS_EXIT_GUARD_MS 宏：退出自动专注后的按键屏蔽时长
  *          - 新增 auto_focus_exit_time 接口：支持退出冷却期状态查询
  *          - MULTI_LONG_PRESS 目标按键改为逻辑索引0(按键1，标准番茄钟 25+5 min)
  ******************************************************************************
  */

#ifndef APP_STATE_H
#define APP_STATE_H

#include "button.h"
#include "led.h"
#include <stdbool.h>
#include <stdint.h>

/* ==================== 系统版本 ==================== */

#define SYSTEM_VERSION "3.4.0"

/* ==================== 计时器配置 ==================== */

#define FOCUS_PREPARING_DURATION    1000    /**< 专注准备阶段时长(ms) */
#define FOCUS_TRANSITION_DURATION   5000    /**< 专注→休息过渡时长(ms) */
#define REST_TRANSITION_DURATION    5000    /**< 休息→专注过渡时长(ms) */

/* ==================== 按钮预设配置 ==================== */
/* 数组索引0~4对应按键1~5(逻辑顺序从左到右) */

#define BUTTON_TIME_BASES       { 5, 10, 15, 25, 30 }       /**< 时间基数(分钟) */
#define BUTTON_FACTORY_FOCUS    { 5,  3,  3,  2,  2 }       /**< 出厂默认专注LED数 */
#define BUTTON_FACTORY_REST     { 1,  1,  1,  0,  0 }       /**< 出厂默认休息LED数(0=单次) */
#define BUTTON_COLOR_STARTS     { LED_COLOR_GREEN,  LED_COLOR_TEAL,  LED_COLOR_GOLD,   LED_COLOR_ROSE,    LED_COLOR_INDIGO }
#define BUTTON_COLOR_ENDS       { LED_COLOR_LIME,   LED_COLOR_CYAN,  LED_COLOR_ORANGE, LED_COLOR_CORAL,   LED_COLOR_VIOLET }

/* ==================== 设置模式配置 ==================== */

#define SETTING_NOTE_DURATION     150     /**< 设置模式提示音时长(ms) */

/* ==================== 声音切换反馈配置 ==================== */

#define SOUND_FEEDBACK_DURATION_MS  800   /**< 声音切换反馈动画时长(ms) */

/* ==================== Flash存储地址 ==================== */

#define FLASH_SETTINGS_ADDRESS  0x08005000  /**< 用户设置Flash起始地址 */

/* ==================== Flash操作状态枚举 ==================== */

/**
  * @brief  Flash操作状态枚举
  */
typedef enum {
    FLASH_STATUS_OK = 0,      /**< 操作成功 */
    FLASH_STATUS_ERROR        /**< 操作失败 */
} flash_status_t;

/* ==================== Flash持久化设置 ==================== */

/* Flash存储设置的结构体，与Flash中的二进制布局一一对应 */
typedef struct {
    uint8_t focus_led_counts[NUM_BUTTON];  /**< 各按键专注LED数量 */
    uint8_t rest_led_counts[NUM_BUTTON];   /**< 各按键休息LED数量 */
    uint8_t led_effect;                    /**< LED效果类型 */
    uint8_t sound_enabled;                 /**< 声音开关 */
} settings_t;

/**
  * @brief  从Flash加载用户设置
  * @note   读取Flash中的设置数据，校验有效性后应用到 app_state。
  *         若校验失败（首次上电或Flash被擦除）则使用出厂默认值并写回Flash
  * @retval 无
  */
void settings_load(void);

/**
  * @brief  保存用户设置到Flash
  * @note   将当前 app_state 中的LED配置、效果类型和声音开关打包写入Flash
  * @retval 无
  */
void settings_save(void);

/* ==================== 系统模式枚举 ==================== */

/**
 * @brief 系统顶层运行模式
 * @note  由按键事件触发切换，scheduler_update()根据模式分发处理函数
 */
typedef enum {
    MODE_IDLE,        /**< 空闲模式 - 待机，等待用户操作 */
    MODE_FOCUS,       /**< 专注模式 - 执行专注/休息计时 */
    MODE_SETTING,     /**< 设置模式 - 调整专注和休息时长 */
    MODE_FLASHLIGHT   /**< 手电筒模式 - LED常亮照明 */
} system_mode_t;

/* ==================== 专注模式阶段枚举 ==================== */

/**
 * @brief 专注模式内部状态机各阶段
 * @note  流转: PREPARING → FOCUSING → FOCUS_TRANSITION → RESTING → REST_TRANSITION → PREPARING(循环)
 */
typedef enum {
    FOCUS_PHASE_PREPARING,        /**< 准备阶段 - 进入专注后的倒计时准备 */
    FOCUS_PHASE_FOCUSING,         /**< 专注阶段 - 专注倒计时进行中 */
    FOCUS_PHASE_FOCUS_TRANSITION, /**< 专注→休息过渡 */
    FOCUS_PHASE_RESTING,          /**< 休息阶段 - 休息倒计时进行中 */
    FOCUS_PHASE_REST_TRANSITION   /**< 休息→专注过渡 */
} focus_phase_t;

/* ==================== 设置模式子模式枚举 ==================== */

/**
 * @brief 设置模式内部的子状态
 * @note  流转: PREPARING → FOCUS → REST → EXIT
 */
typedef enum {
    SETTING_PHASE_PREPARING,  /**< 准备阶段 - 进入设置时的过渡 */
    SETTING_PHASE_FOCUS,      /**< 设置专注时长 */
    SETTING_PHASE_REST,       /**< 设置休息时长 */
    SETTING_PHASE_EXIT        /**< 退出设置 - 保存参数 */
} setting_phase_t;

/* ==================== 系统模式状态接口 ==================== */

/** 获取/设置当前系统模式 */
system_mode_t  app_get_mode(void);
void           app_set_mode(system_mode_t mode);

/** 获取/设置当前专注阶段 */
focus_phase_t  app_get_phase(void);
void           app_set_phase(focus_phase_t phase);

/** 获取/设置当前设置子模式 */
setting_phase_t app_get_setting_submode(void);
void           app_set_setting_submode(setting_phase_t submode);

/** 获取/设置当前活跃按键ID */
uint8_t        app_get_active_button_id(void);
void           app_set_active_button_id(uint8_t id);

/** 获取/设置触发设置模式的按键ID */
uint8_t        app_get_setting_button_id(void);
void           app_set_setting_button_id(uint8_t id);

/** 获取/设置/递增设置模式提示计时计数 */
uint32_t       app_get_setting_note_count(void);
void           app_set_setting_note_count(uint32_t count);
void           app_inc_setting_note_count(void);

/* ==================== 用户偏好接口 ==================== */

/** 获取/设置当前LED效果类型 */
led_effect_type_t app_get_led_effect(void);
void           app_set_led_effect(led_effect_type_t effect);

/** 获取/设置声音开关状态 */
bool           app_is_sound_enabled(void);
void           app_set_sound_enabled(bool enabled);

/* ==================== 声音切换反馈接口 ==================== */

/** 获取/设置声音切换反馈是否活跃 */
bool           app_is_sound_feedback_active(void);
void           app_set_sound_feedback_active(bool active);

/** 获取/设置声音切换反馈开始时间戳 */
uint32_t       app_get_sound_feedback_time(void);
void           app_set_sound_feedback_time(uint32_t time);

/* ==================== 模式切换辅助接口 ==================== */

/** 获取/设置进入手电筒前的模式 */
system_mode_t  app_get_previous_mode(void);
void           app_set_previous_mode(system_mode_t mode);

/** 获取/设置空闲模式起始时间戳 */
uint32_t       app_get_idle_start_time(void);
void           app_set_idle_start_time(uint32_t time);

/** 获取/设置当前系统滴答计数(ms) */
uint32_t       app_get_system_tick(void);
void           app_set_system_tick(uint32_t tick);

/* ==================== 自动专注模式接口 ==================== */

/** 获取/设置自动专注模式标志(多键长按触发，松手自动退出) */
bool           app_is_auto_focus_active(void);
void           app_set_auto_focus_active(bool active);

/**
 * @brief 自动专注退出冷却时间戳
 * @note  当按键数降到<2时记录当前时间戳，在冷却期(AUTO_FOCUS_EXIT_GUARD_MS)内
 *        屏蔽按键事件，防止从盒子取出时误触发其他定时器。
 *        值为0表示未处于退出冷却状态。
 */
#define AUTO_FOCUS_EXIT_GUARD_MS  1500U  /**< 退出自动专注后的按键屏蔽时长(ms) */

uint32_t       app_get_auto_focus_exit_time(void);
void           app_set_auto_focus_exit_time(uint32_t time);
bool           app_is_auto_focus_exiting(void);  /**< 是否正处于退出冷却期 */

/* ==================== 按钮配置数组接口 ==================== */

/** 获取/设置指定按键的专注LED数量 */
uint8_t        app_get_focus_led_count(uint8_t btn_id);
void           app_set_focus_led_count(uint8_t btn_id, uint8_t count);

/** 获取/设置指定按键的休息LED数量 */
uint8_t        app_get_rest_led_count(uint8_t btn_id);
void           app_set_rest_led_count(uint8_t btn_id, uint8_t count);

/** 获取当前活跃按键的有效专注/休息LED数量(0时回退出厂默认) */
uint8_t        app_get_effective_focus_leds(void);
uint8_t        app_get_effective_rest_leds(void);

/* ==================== 按钮常量配置（只读，extern数组） ==================== */

extern const uint8_t  button_time_bases[NUM_BUTTON];     /**< 时间基数(分钟) */
extern const uint32_t button_color_starts[NUM_BUTTON];   /**< 渐变起始色(GRB) */
extern const uint32_t button_color_ends[NUM_BUTTON];     /**< 渐变结束色(GRB) */
extern const uint8_t  factory_focus_leds[NUM_BUTTON];    /**< 出厂默认专注LED数 */
extern const uint8_t  factory_rest_leds[NUM_BUTTON];     /**< 出厂默认休息LED数 */

#endif /* APP_STATE_H */
