/**
  ******************************************************************************
  * @file    modes.c
  * @brief   模式处理模块实现 - 专注模式与设置模式的定时器/LED/蜂鸣器逻辑
  * @version 3.4
  * @date    2026-05-29
  * @note    本文件实现各模式在主循环中的周期性处理函数和按键事件处理函数:
  *
  *          专注模式(focus_mode):
  *          - focus_mode_handle(): 定时器阶段推进 + LED渲染(进度条/流星/呼吸/脉冲/闪烁)
  *          - focus_mode_handle_button(): 按键事件处理(长按退出/多键长按/双击手电筒/短按切换效果)
  *          - 自动专注退出冷却逻辑: 从盒子取出时防误触(AUTO_FOCUS_EXIT_GUARD_MS)
  *
  *          设置模式(setting_mode):
  *          - setting_mode_handle(): LED显示当前设置的专注/休息LED数量
  *          - setting_mode_handle_button(): 短按调整LED数(0~10循环)，长按确认进入下一阶段
  *
  *          阶段状态机(专注模式):
  *          PREPARING(准备) → FOCUSING(专注) → FOCUS_TRANSITION(过渡) → RESTING(休息)
  *            → REST_TRANSITION(过渡) → PREPARING(循环)
  *
  *          阶段状态机(设置模式):
  *          PREPARING(提示) → FOCUS(设专注) → REST(设休息) → EXIT(退出)
  ******************************************************************************
  */

#include "modes.h"
#include "timer.h"
#include "led.h"
#include "piezo.h"
#include "battery.h"
#include "button.h"
#include "py32f0xx_hal.h"

/* ==================== 专注模式: 时长计算 ==================== */

/**
  * @brief  计算当前按键对应的专注时长(ms)
  * @note   公式: 专注LED数 × 时间基数(分钟) × 60 × 1000
  *         例: 按键1(5min基数) × 5颗LED = 25分钟 = 1500000ms
  * @retval 专注时长(ms)
  */
uint32_t focus_mode_get_focus_duration(void)
{
    return (uint32_t)app_get_effective_focus_leds() * button_time_bases[app_get_active_button_id()] * 60 * 1000;
}

/**
  * @brief  计算当前按键对应的休息时长(ms)
  * @note   公式: 休息LED数 × 时间基数(分钟) × 60 × 1000
  *         若休息LED数为0(单次模式，无休息)，返回0
  * @retval 休息时长(ms)，0表示无休息阶段
  */
uint32_t focus_mode_get_rest_duration(void)
{
    uint8_t rest_leds = app_get_effective_rest_leds();
    if (rest_leds == 0) {
        return 0;
    }
    return (uint32_t)rest_leds * button_time_bases[app_get_active_button_id()] * 60 * 1000;
}

/* ==================== 专注模式: 主循环处理 ==================== */

/**
  * @brief  专注模式主循环处理函数(每10ms调用一次)
  * @note   职责分两部分:
  *
  *         1. 自动专注退出冷却逻辑(仅auto_focus_active时):
  *            - 按键数≥2(盒子压住): 取消冷却，继续专注
  *            - 按键数<2首次检测: 启动1500ms冷却计时，期间不退出
  *            - 冷却期满(按键仍<2): 真正退出到IDLE
  *
  *         2. 定时器阶段推进 + LED渲染:
  *            - 定时器完成后切换到下一阶段(100ms去抖)
  *            - 根据当前阶段渲染LED效果:
  *              PREPARING: 电池电量闪烁(低电红色/高电绿色)
  *              FOCUSING:   进度条或流星(根据用户偏好)
  *              FOCUS_TRANSITION: 呼吸灯(专注结束色)
  *              RESTING:    进度条或流星(反方向)
  *              REST_TRANSITION: 红色脉冲 + 蜂鸣器提醒
  * @retval 无
  */
void focus_mode_handle(void)
{
    uint32_t now = app_get_system_tick();

    if (app_is_auto_focus_active()) {
        uint8_t pressed = button_get_pressed_count();

        if (pressed >= 2) {
            /* 重新塞入盒子或按键仍被卡住：取消退出冷却，继续自动专注 */
            app_set_auto_focus_exit_time(0);
        } else if (app_get_auto_focus_exit_time() == 0) {
            /* 首次检测到按键数 < 2：启动退出冷却计时，期间继续保持专注状态 */
            app_set_auto_focus_exit_time(now);
        } else if (!app_is_auto_focus_exiting()) {
            /* 冷却期已满(AUTO_FOCUS_EXIT_GUARD_MS)：真正退出到空闲模式 */
            app_set_auto_focus_active(false);
            app_set_auto_focus_exit_time(0);
            app_set_mode(MODE_IDLE);
            timer_stop();
            led_clear_all();
            piezo_stop();
            return;
        }
        /* 冷却期内：继续向下执行，LED仍正常显示，给用户视觉反馈 */
    }

    static uint32_t last_timer_update = 0;

    if (timer_is_finished(now) && (now - last_timer_update > 100)) {
        last_timer_update = now;

        switch (app_get_phase()) {
            case FOCUS_PHASE_PREPARING:
                app_set_phase(FOCUS_PHASE_FOCUSING);
                timer_start(now, focus_mode_get_focus_duration());
                break;
            case FOCUS_PHASE_FOCUSING:
                app_set_phase(FOCUS_PHASE_FOCUS_TRANSITION);
                timer_start(now, FOCUS_TRANSITION_DURATION);
                break;
            case FOCUS_PHASE_FOCUS_TRANSITION:
                if (app_get_effective_rest_leds() > 0) {
                    app_set_phase(FOCUS_PHASE_RESTING);
                    timer_start(now, focus_mode_get_rest_duration());
                } else {
                    app_set_mode(MODE_IDLE);
                }
                break;
            case FOCUS_PHASE_RESTING:
                app_set_phase(FOCUS_PHASE_REST_TRANSITION);
                timer_start(now, REST_TRANSITION_DURATION);
                break;
            case FOCUS_PHASE_REST_TRANSITION:
                app_set_phase(FOCUS_PHASE_PREPARING);
                timer_start(now, FOCUS_PREPARING_DURATION);
                break;
        }
    }

    float progress = timer_get_progress(now);
    uint32_t color_start = button_color_starts[app_get_active_button_id()];
    uint32_t color_end = button_color_ends[app_get_active_button_id()];

    switch (app_get_phase()) {
        case FOCUS_PHASE_PREPARING: {
            float bat_val = battery_get_level();
            led_do_blinking(now, bat_val, BLINKING_BATTERY_LOW_COLOR, BLINKING_BATTERY_HIGH_COLOR);
            break;
        }
        case FOCUS_PHASE_FOCUSING: {
            if (app_get_led_effect() == LED_EFFECT_PROGRESS_BAR) {
                led_do_progress_bar(progress, color_start, color_end, 1);
            } else {
                led_do_meteor(progress, color_start, color_end, 1);
            }
            break;
        }
        case FOCUS_PHASE_FOCUS_TRANSITION: {
            led_do_breathing(color_end);
            break;
        }
        case FOCUS_PHASE_RESTING: {
            if (app_get_led_effect() == LED_EFFECT_PROGRESS_BAR) {
                led_do_progress_bar(progress, color_start, color_end, 0);
            } else {
                led_do_meteor(progress, color_start, color_end, 0);
            }
            break;
        }
        case FOCUS_PHASE_REST_TRANSITION: {
            led_do_pulsing(LED_COLOR_RED);
            if (app_is_sound_enabled()) {
                piezo_play_alert_sound();
            }
            break;
        }
    }
}

/* ==================== 专注模式: 按键事件处理 ==================== */

/**
  * @brief  专注模式按键事件处理
  * @note   在专注模式运行期间，按键事件的分发逻辑:
  *         - 长按: 立即退出到IDLE，停止定时器和LED
  *         - 多键长按: 重新触发自动专注(按键1标准番茄钟)，进入准备阶段
  *         - 双击: 保存当前模式，切换到手电筒模式，暂停定时器
  *         - 短按: 根据当前阶段执行不同操作:
  *           · FOCUSING:          切换LED效果(进度条↔流星)
  *           · FOCUS_TRANSITION: 跳过过渡，直接开始休息
  *           · RESTING:           跳过休息，回到准备阶段
  *           · REST_TRANSITION:   跳过过渡，回到准备阶段
  * @param  button_id   触发事件的按键逻辑索引(0~4)
  * @param  button_type 按键事件类型(BUTTON_TYPE_*)
  * @retval 无
  */
void focus_mode_handle_button(uint8_t button_id, uint8_t button_type)
{
    (void)button_id;
    uint32_t now = app_get_system_tick();

    if (button_type == BUTTON_TYPE_LONG_PRESS) {
        app_set_mode(MODE_IDLE);
        timer_stop();
        led_clear_all();
        piezo_stop();
    } else if (button_type == BUTTON_TYPE_MULTI_LONG_PRESS) {
        app_set_auto_focus_active(true);
        app_set_active_button_id(0);  /* 按键1(逻辑索引0): 25min专注 + 5min休息(标准番茄钟) */
        app_set_phase(FOCUS_PHASE_PREPARING);
        timer_start(now, FOCUS_PREPARING_DURATION);
    } else if (button_type == BUTTON_TYPE_DOUBLE_CLICK) {
        app_set_previous_mode(MODE_FOCUS);
        app_set_mode(MODE_FLASHLIGHT);
        timer_pause(HAL_GetTick());
    } else if (button_type == BUTTON_TYPE_SHORT_PRESS) {
        focus_phase_t phase = app_get_phase();
        if (phase == FOCUS_PHASE_FOCUSING) {
            led_effect_type_t new_effect = (app_get_led_effect() == LED_EFFECT_PROGRESS_BAR) ? LED_EFFECT_METEOR : LED_EFFECT_PROGRESS_BAR;
            app_set_led_effect(new_effect);
            settings_save();
        } else if (phase == FOCUS_PHASE_FOCUS_TRANSITION) {
            if (app_get_effective_rest_leds() > 0) {
                app_set_phase(FOCUS_PHASE_RESTING);
                timer_start(now, focus_mode_get_rest_duration());
            } else {
                app_set_mode(MODE_IDLE);
            }
        } else if (phase == FOCUS_PHASE_RESTING) {
            app_set_phase(FOCUS_PHASE_PREPARING);
            timer_start(now, FOCUS_PREPARING_DURATION);
        } else if (phase == FOCUS_PHASE_REST_TRANSITION) {
            app_set_phase(FOCUS_PHASE_PREPARING);
            timer_start(now, FOCUS_PREPARING_DURATION);
        }
    }
}

/* ==================== 设置模式: 辅助函数 ==================== */

/**
  * @brief  在LED灯带上显示指定数量的点亮LED(用于设置模式)
  * @note   前count颗LED点亮为指定颜色(亮度255)，
  *         其余LED关闭。直接写入leds缓冲区，需led_update()后生效。
  * @param  color  GRB格式的颜色值
  * @param  count  点亮的LED数量(0~NUM_LEDS)
  * @retval 无
  */
static void led_show_setting_count(uint32_t color, uint8_t count)
{
    for (uint8_t i = 0; i < NUM_LEDS; i++) {
        if (i < count) {
            led_set_led_color(i, color);
            led_set_led_intensity(i, 255);
        } else {
            led_set_led_color(i, LED_COLOR_OFF);
            led_set_led_intensity(i, 0);
        }
    }
}

/* ==================== 设置模式: 主循环处理 ==================== */

/**
  * @brief  设置模式主循环处理函数(每10ms调用一次)
  * @note   根据设置子阶段显示不同内容:
  *         - PREPARING: 脉冲动画提示，持续SETTING_NOTE_DURATION后进入FOCUS设置
  *         - FOCUS:     显示当前按键的专注LED数量(亮色)
  *         - REST:      显示当前按键的休息LED数量(灭色)
  *         - EXIT:      橙色脉冲动画提示保存完成，持续后自动回到IDLE
  * @retval 无
  */
void setting_mode_handle(void)
{
    uint32_t color_start = button_color_starts[app_get_setting_button_id()];

    setting_phase_t submode = app_get_setting_submode();

    if (submode == SETTING_PHASE_PREPARING) {
        if (app_get_setting_note_count() > SETTING_NOTE_DURATION) {
            app_set_setting_submode(SETTING_PHASE_FOCUS);
        } else {
            app_inc_setting_note_count();
            led_do_pulsing(color_start);
        }
    } else if (submode == SETTING_PHASE_FOCUS) {
        led_show_setting_count(button_color_starts[app_get_setting_button_id()],
                               app_get_focus_led_count(app_get_setting_button_id()));
    } else if (submode == SETTING_PHASE_REST) {
        led_show_setting_count(button_color_ends[app_get_setting_button_id()],
                               app_get_rest_led_count(app_get_setting_button_id()));
    } else {
        if (app_get_setting_note_count() > SETTING_NOTE_DURATION) {
            app_set_mode(MODE_IDLE);
        } else {
            app_inc_setting_note_count();
            led_do_pulsing(LED_COLOR_ORANGE);
        }
    }
}

/* ==================== 设置模式: 按键事件处理 ==================== */

/**
  * @brief  设置模式按键事件处理
  * @note   在设置模式运行期间，按键事件的分发逻辑:
  *         - 短按:
  *           · FOCUS阶段: 循环调整专注LED数量(0→1→2→...→10→0)
  *           · REST阶段:  循环调整休息LED数量(0→1→2→...→10→0)
  *         - 长按:
  *           · FOCUS阶段且LED数为0: 保存设置，进入EXIT退出阶段
  *           · FOCUS阶段且LED数非0: 进入REST休息设置阶段
  *           · REST阶段: 保存设置，进入EXIT退出阶段
  * @param  button_id   触发事件的按键逻辑索引(设置期间必须匹配setting_button_id)
  * @param  button_type 按键事件类型(BUTTON_TYPE_*)
  * @retval 无
  */
void setting_mode_handle_button(uint8_t button_id, uint8_t button_type)
{
    setting_phase_t submode = app_get_setting_submode();

    if (button_type == BUTTON_TYPE_SHORT_PRESS) {
        if (submode == SETTING_PHASE_FOCUS) {
            uint8_t count = app_get_focus_led_count(button_id);
            app_set_focus_led_count(button_id, (count + 1) % 11);
        } else if (submode == SETTING_PHASE_REST) {
            uint8_t count = app_get_rest_led_count(button_id);
            app_set_rest_led_count(button_id, (count + 1) % 11);
        }
    } else if (button_type == BUTTON_TYPE_LONG_PRESS) {
        if (submode == SETTING_PHASE_FOCUS) {
            if (app_get_focus_led_count(button_id) == 0) {
                settings_save();
                app_set_setting_submode(SETTING_PHASE_EXIT);
                app_set_setting_note_count(0);
            } else {
                app_set_setting_submode(SETTING_PHASE_REST);
            }
        } else if (submode == SETTING_PHASE_REST) {
            settings_save();
            app_set_setting_submode(SETTING_PHASE_EXIT);
            app_set_setting_note_count(0);
        }
    }
}
