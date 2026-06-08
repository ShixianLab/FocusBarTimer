/**
  ******************************************************************************
  * @file    mode_handler.c
  * @brief   模式切换与按键事件分发模块实现
  * @version 3.4
  * @date    2026-05-29
  * @note    本文件实现按键事件到模式处理的分发逻辑:
  *
  *          核心入口: mode_handler_callback()
  *            - 将物理按键ID转换为逻辑ID(左右镜像翻转)
  *            - 自动专注退出冷却期间拦截所有按键(防误触)
  *            - 根据当前模式分发到对应处理函数
  *
  *          IDLE模式: handle_idle_button()
  *            - 短按: 启动专注模式(按键对应的番茄钟)
  *            - 长按: 进入设置模式(调整该按键的LED数量)
  *            - 多键长按: 启动自动专注(按键1标准番茄钟25+5min)
  *            - 双击: 进入手电筒模式
  *            - 三击: 切换声音开关(带LED/蜂鸣器反馈动画)
  *
  *          FLASHLIGHT模式: flashlight_mode_handle/button()
  *            - 任何按键: 退出手电筒，恢复之前模式(恢复暂停的定时器)
  *
  *          FOCUS/SETTING模式的按键处理委托给 modes.c 实现。
  ******************************************************************************
  */

#include "mode_handler.h"
#include "modes.h"
#include "timer.h"
#include "button.h"
#include "piezo.h"
#include "led.h"
#include "py32f0xx_hal.h"

/* ==================== 私有函数: 声音切换 ==================== */

/**
  * @brief  切换声音开关
  * @note   翻转声音状态并保存到Flash。开启声音时蜂鸣器播放上升确认音，
  *         关闭声音时LED播放红色脉冲动画。
  *         两种情况都会激活声音反馈计时(SOUND_FEEDBACK_DURATION_MS)，
  *         防止IDLE模式在反馈期间进入低功耗或清除LED。
  * @retval 无
  */
static void toggle_sound(void)
{
    uint32_t now = app_get_system_tick();
    bool new_sound = !app_is_sound_enabled();
    app_set_sound_enabled(new_sound);
    settings_save();

    if (new_sound) {
        piezo_play_sound_on_confirmation();
        app_set_sound_feedback_active(true);
        app_set_sound_feedback_time(now);
    } else {
        app_set_sound_feedback_active(true);
        app_set_sound_feedback_time(now);
    }
}

/* ==================== 私有函数: IDLE模式按键处理 ==================== */

/**
  * @brief  IDLE模式按键事件处理
  * @note   从空闲模式出发，根据按键类型进入不同的功能模式:
  *         - 短按: 启动专注模式，使用该按键的LED配置(时间基数×LED数)
  *         - 长按: 进入设置模式，可调整该按键的专注/休息LED数量
  *         - 多键长按: 启动自动专注(标准番茄钟: 按键1=25min专注+5min休息)
  *         - 双击: 进入手电筒模式(记录前序模式为IDLE)
  *         - 三击: 切换声音开关
  * @param  button_id   触发事件的按键逻辑索引(0~4)
  * @param  button_type 按键事件类型(BUTTON_TYPE_*)
  * @retval 无
  */
static void handle_idle_button(uint8_t button_id, uint8_t button_type)
{
    if (button_type == BUTTON_TYPE_SHORT_PRESS) {
        uint32_t now = app_get_system_tick();
        app_set_active_button_id(button_id);
        app_set_mode(MODE_FOCUS);
        app_set_phase(FOCUS_PHASE_PREPARING);
        timer_start(now, FOCUS_PREPARING_DURATION);
    } else if (button_type == BUTTON_TYPE_LONG_PRESS) {
        app_set_setting_button_id(button_id);
        app_set_mode(MODE_SETTING);
        app_set_setting_submode(SETTING_PHASE_PREPARING);
        app_set_setting_note_count(0);
    } else if (button_type == BUTTON_TYPE_MULTI_LONG_PRESS) {
        uint32_t now = app_get_system_tick();
        app_set_auto_focus_active(true);
        app_set_active_button_id(0);  /* 按键1(逻辑索引0): 5min基数 × 5LED = 25min专注 + 5min休息(标准番茄钟) */
        app_set_mode(MODE_FOCUS);
        app_set_phase(FOCUS_PHASE_PREPARING);
        timer_start(now, FOCUS_PREPARING_DURATION);
    } else if (button_type == BUTTON_TYPE_DOUBLE_CLICK) {
        app_set_previous_mode(MODE_IDLE);
        app_set_mode(MODE_FLASHLIGHT);
    } else if (button_type == BUTTON_TYPE_TRIPLE_CLICK) {
        toggle_sound();
    }
}

/* ==================== 手电筒模式 ==================== */

/**
  * @brief  手电筒模式主循环处理
  * @note   所有LED设为白色、亮度255(最亮)
  * @retval 无
  */
void flashlight_mode_handle(void)
{
    led_set_color(LED_COLOR_WHITE);
    led_set_intensity(255);
}

/**
  * @brief  手电筒模式按键事件处理
  * @note   任何按键触发都会退出手电筒模式，恢复到进入前的模式。
  *         如果之前是从专注模式切换过来的，恢复暂停中的定时器。
  * @param  button_id   按键逻辑索引(未使用)
  * @param  button_type 按键事件类型(未使用)
  * @retval 无
  */
void flashlight_mode_handle_button(uint8_t button_id, uint8_t button_type)
{
    (void)button_id;
    (void)button_type;

    system_mode_t prev = app_get_previous_mode();
    app_set_mode(prev);

    if (prev == MODE_FOCUS && timer_is_paused()) {
        timer_resume(HAL_GetTick());
    }
}

/* ==================== 公共接口: 按键事件分发入口 ==================== */

/**
  * @brief  按键事件回调入口函数(由button模块调用)
  * @note   这是所有按键事件的唯一入口，负责:
  *         1. 将物理按键索引转换为逻辑索引(左右镜像: 物理i → 逻辑4-i)
  *         2. 自动专注退出冷却期间拦截所有按键(防误触，1.5秒冷却)
  *         3. 根据当前系统模式分发到对应的处理函数:
  *            - MODE_IDLE:      handle_idle_button()
  *            - MODE_FOCUS:     focus_mode_handle_button()
  *            - MODE_SETTING:   setting_mode_handle_button()(仅响应当前设置的按键)
  *            - MODE_FLASHLIGHT: flashlight_mode_handle_button()
  * @param  button_id   按键物理索引(由button模块传入，内部转换为逻辑索引)
  * @param  button_type 按键事件类型(BUTTON_TYPE_*)
  * @retval 无
  */
void mode_handler_callback(uint8_t button_id, uint8_t button_type)
{
    button_id = button_physical_to_logical(button_id);

    if (button_id >= NUM_BUTTON) {
        return;
    }

    /* 自动专注退出冷却期间屏蔽所有按键，防止从盒子取出时误触发其他定时器 */
    if (app_is_auto_focus_exiting()) {
        return;
    }

    switch (app_get_mode()) {
        case MODE_IDLE:
            handle_idle_button(button_id, button_type);
            break;
        case MODE_FOCUS:
            focus_mode_handle_button(button_id, button_type);
            break;
        case MODE_SETTING:
            if (button_id != app_get_setting_button_id()) {
                break;
            }
            setting_mode_handle_button(button_id, button_type);
            break;
        case MODE_FLASHLIGHT:
            flashlight_mode_handle_button(button_id, button_type);
            break;
    }
}
