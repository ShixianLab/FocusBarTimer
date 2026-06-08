/**
  ******************************************************************************
  * @file    app_state.c
  * @brief   应用共享状态管理模块实现
  * @version 3.4
  * @date    2026-05-29
  * @note    所有状态变量定义为模块级 static，仅通过 app_state.h 暴露的接口访问。
  *          按钮常量数组（时间基数/颜色/出厂默认值）也在此管理。
  *          合并内容(P4.3):
  *          - bsp_flash.c: Flash擦除/写入/读取操作(改为static)
  *          - settings.c: Flash持久化设置的加载/保存
  *
  *          变更记录(v3.4):
  *          - 新增 auto_focus_exit_time 状态变量及配套接口
  *          - app_is_auto_focus_exiting() 支持退出冷却期判断
  ******************************************************************************
  */

#include "app_state.h"
#include "button.h"
#include "py32f0xx_hal.h"
#include "py32f002b_hal_flash.h"

/* ==================== Flash底层操作(内部static) ==================== */

#ifndef HW32_REG
	#define HW32_REG(__ADDRESS__) (*((volatile uint32_t *)(__ADDRESS__)))
#endif

/**
  * @brief  擦除FLASH页
  * @note   擦除指定地址开始的若干页，将所有位恢复为1（0xFFFFFFFF）。
  *         Flash存储器的物理特性决定了：
  *         - 编程操作只能将1变为0，不能将0变为1
  *         - 因此修改数据前必须先擦除，将目标区域全部恢复为1
  *         - 擦除操作以页为单位，不能只擦除单个字节或字
  *         操作流程：解锁Flash → 配置擦除参数 → 执行擦除 → 锁定Flash
  * @param  page_address  要擦除的起始页地址（必须是页对齐的地址）
  * @param  page_count    要擦除的页数量
  * @retval flash_status_t 操作状态：FLASH_STATUS_OK成功，FLASH_STATUS_ERROR失败
  */
static flash_status_t bsp_flash_erase_page(uint32_t page_address, uint32_t page_count)
{
    uint32_t page_error = 0;
    FLASH_EraseInitTypeDef erase_init = {0};
    HAL_StatusTypeDef status;

    status = HAL_FLASH_Unlock();
    if (status != HAL_OK) {
        return FLASH_STATUS_ERROR;
    }

    erase_init.TypeErase = FLASH_TYPEERASE_PAGEERASE;
    erase_init.PageAddress = page_address;
    erase_init.NbPages = page_count;

    status = HAL_FLASHEx_Erase(&erase_init, &page_error);
    if (status != HAL_OK) {
        HAL_FLASH_Lock();
        return FLASH_STATUS_ERROR;
    }

    HAL_FLASH_Lock();
    return FLASH_STATUS_OK;
}

/**
  * @brief  写入FLASH页
  * @note   将数据写入Flash的指定地址。写入流程：先擦除整页 → 解锁 → 按页编程 → 锁定。
  *         关键实现细节：
  *         - 写入前必须先擦除：因为Flash只能从1变0，已有0的位无法再变为1
  *         - page_address计算：将目标地址对齐到页起始地址（地址 & ~(PAGE_SIZE-1)）
  *         - 按页写入：HAL_FLASH_Program使用FLASH_TYPEPROGRAM_PAGE模式，
  *           一次写入整页数据，data指针指向的数据必须至少有FLASH_PAGE_SIZE字节
  *         注意：此函数会擦除目标地址所在的整页，请确保页内其他数据已备份
  * @param  address  目标写入地址
  * @param  data     要写入的数据指针（uint32_t数组），数据量应至少为FLASH_PAGE_SIZE字节
  * @retval flash_status_t 操作状态：FLASH_STATUS_OK成功，FLASH_STATUS_ERROR失败
  */
static flash_status_t bsp_flash_write_page(uint32_t address, uint32_t *data)
{
    bsp_flash_erase_page(address, 1);

    uint32_t page_address = address & ~(FLASH_PAGE_SIZE - 1);

    HAL_StatusTypeDef status;

    status = HAL_FLASH_Unlock();
    if (status != HAL_OK) {
        return FLASH_STATUS_ERROR;
    }

    status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_PAGE, page_address, data);

    if (status != HAL_OK) {
        HAL_FLASH_Lock();
        return FLASH_STATUS_ERROR;
    }

    HAL_FLASH_Lock();
    return FLASH_STATUS_OK;
}

/**
  * @brief  读取FLASH
  * @note   从Flash指定地址读取数据。Flash可直接按字（32位）读取，无需解锁。
  *         使用HW32_REG宏直接访问内存地址，每次读取4字节（一个uint32_t字）。
  *         Flash读取无需解锁，因为读取是安全操作。
  * @param  address  读取起始地址
  * @param  data     存储读取数据的缓冲区（uint32_t数组）
  * @param  size     读取大小（字节），必须为4的倍数
  * @retval flash_status_t 操作状态，始终返回FLASH_STATUS_OK（读取不会失败）
  */
static flash_status_t bsp_flash_read(uint32_t address, uint32_t *data, uint32_t size)
{
    uint32_t addr = 0;

    while (addr < size)
    {
        data[addr/4] = HW32_REG(address + addr);
        addr += 4;
    }
    return FLASH_STATUS_OK;
}

/* ==================== 模块级状态变量 ==================== */

/* 当前系统模式：空闲(IDLE)/专注(FOCUS)/设置(SETTING)/手电筒(FLASHLIGHT) */
static system_mode_t current_mode = MODE_IDLE;

/* 当前专注阶段：准备/专注中/专注过渡/休息中/休息过渡 */
static focus_phase_t current_phase = FOCUS_PHASE_PREPARING;

/* 当前设置阶段：准备/设置专注LED/设置休息LED/退出 */
static setting_phase_t current_setting_submode = SETTING_PHASE_PREPARING;

/* 设置模式中的提示计时计数，用于控制提示动画的持续时间 */
static uint32_t setting_note_time_count = 0;

/* 触发设置模式的按键ID，设置过程中只响应该按键 */
static uint8_t setting_button_id = 0;

/* 当前活跃的按键ID，标识正在执行专注计时的按键 */
static uint8_t active_button_id = 0;

/* 当前LED效果类型：进度条(LED_EFFECT_PROGRESS_BAR)或流星(LED_EFFECT_METEOR) */
static led_effect_type_t current_led_effect = LED_EFFECT_PROGRESS_BAR;

/* 声音开关，true=开启提示音，false=静音 */
static bool sound_enabled = true;

/* 声音切换反馈是否活跃，用于IDLE模式中显示确认动画 */
static bool sound_feedback_active = false;

/* 声音切换反馈动画开始时间戳 */
static uint32_t sound_feedback_time = 0;

/* 进入手电筒模式前保存的模式，退出手电筒时恢复到该模式 */
static system_mode_t previous_mode = MODE_IDLE;

/* 空闲模式起始时间戳，用于判断是否超时进入低功耗 */
static uint32_t idle_start_time = 0;

/* 自动专注模式标志，多键长按触发，松手(<2键)自动退出 */
static bool auto_focus_active = false;

/* 自动专注退出冷却时间戳(ms)，0=未处于冷却期 */
/* 当按键数降至<2时记录时间，AUTO_FOCUS_EXIT_GUARD_MS内屏蔽按键，防止从盒子取出时误触发 */
static uint32_t auto_focus_exit_time = 0;

/* 系统滴答计数，记录当前系统运行时间(ms) */
static uint32_t system_tick = 0;

/* ==================== 用户可配置的按钮参数 ==================== */

/* 每个按键对应的专注LED数量(用户可配置)，0表示使用出厂默认值 */
static uint8_t focus_led_counts[NUM_BUTTON] = BUTTON_FACTORY_FOCUS;

/* 每个按键对应的休息LED数量(用户可配置)，0表示使用出厂默认值 */
static uint8_t rest_led_counts[NUM_BUTTON] = BUTTON_FACTORY_REST;

/* ==================== 按钮常量配置（只读，extern声明在app_state.h） ==================== */

/* 每个按键的时间基数(分钟)，专注/休息时长 = LED数量 × 时间基数 */
const uint8_t button_time_bases[NUM_BUTTON] = BUTTON_TIME_BASES;

/* 出厂默认的专注LED数量，用于用户设置值为0时的回退 */
const uint8_t factory_focus_leds[NUM_BUTTON] = BUTTON_FACTORY_FOCUS;

/* 出厂默认的休息LED数量，用于用户设置值为0时的回退 */
const uint8_t factory_rest_leds[NUM_BUTTON] = BUTTON_FACTORY_REST;

/* 每个按键的LED渐变起始颜色，用于专注/休息阶段的进度条颜色 */
const uint32_t button_color_starts[NUM_BUTTON] = BUTTON_COLOR_STARTS;

/* 每个按键的LED渐变结束颜色 */
const uint32_t button_color_ends[NUM_BUTTON] = BUTTON_COLOR_ENDS;

/* ==================== 系统模式状态接口实现 ==================== */

system_mode_t app_get_mode(void) { return current_mode; }
void app_set_mode(system_mode_t mode) { current_mode = mode; }

focus_phase_t app_get_phase(void) { return current_phase; }
void app_set_phase(focus_phase_t phase) { current_phase = phase; }

setting_phase_t app_get_setting_submode(void) { return current_setting_submode; }
void app_set_setting_submode(setting_phase_t submode) { current_setting_submode = submode; }

uint8_t app_get_active_button_id(void) { return active_button_id; }
void app_set_active_button_id(uint8_t id) { active_button_id = id; }

uint8_t app_get_setting_button_id(void) { return setting_button_id; }
void app_set_setting_button_id(uint8_t id) { setting_button_id = id; }

uint32_t app_get_setting_note_count(void) { return setting_note_time_count; }
void app_set_setting_note_count(uint32_t count) { setting_note_time_count = count; }
void app_inc_setting_note_count(void) { setting_note_time_count++; }

/* ==================== 用户偏好接口实现 ==================== */

led_effect_type_t app_get_led_effect(void) { return current_led_effect; }
void app_set_led_effect(led_effect_type_t effect) { current_led_effect = effect; }

bool app_is_sound_enabled(void) { return sound_enabled; }
void app_set_sound_enabled(bool enabled) { sound_enabled = enabled; }

bool app_is_sound_feedback_active(void) { return sound_feedback_active; }
void app_set_sound_feedback_active(bool active) { sound_feedback_active = active; }

uint32_t app_get_sound_feedback_time(void) { return sound_feedback_time; }
void app_set_sound_feedback_time(uint32_t time) { sound_feedback_time = time; }

/* ==================== 模式切换辅助接口实现 ==================== */

system_mode_t app_get_previous_mode(void) { return previous_mode; }
void app_set_previous_mode(system_mode_t mode) { previous_mode = mode; }

uint32_t app_get_idle_start_time(void) { return idle_start_time; }
void app_set_idle_start_time(uint32_t time) { idle_start_time = time; }

uint32_t app_get_system_tick(void) { return system_tick; }
void app_set_system_tick(uint32_t tick) { system_tick = tick; }

bool app_is_auto_focus_active(void) { return auto_focus_active; }
void app_set_auto_focus_active(bool active) { auto_focus_active = active; }

uint32_t app_get_auto_focus_exit_time(void) { return auto_focus_exit_time; }
void app_set_auto_focus_exit_time(uint32_t time) { auto_focus_exit_time = time; }

bool app_is_auto_focus_exiting(void)
{
    if (auto_focus_exit_time == 0) return false;
    /* 若系统滴答已超过冷却期，视为冷却已结束（边界保护） */
    return (system_tick - auto_focus_exit_time) < AUTO_FOCUS_EXIT_GUARD_MS;
}

/* ==================== 按钮配置数组接口实现 ==================== */

uint8_t app_get_focus_led_count(uint8_t btn_id)
{
    if (btn_id >= NUM_BUTTON) return 0;
    return focus_led_counts[btn_id];
}

void app_set_focus_led_count(uint8_t btn_id, uint8_t count)
{
    if (btn_id >= NUM_BUTTON) return;
    focus_led_counts[btn_id] = count;
}

uint8_t app_get_rest_led_count(uint8_t btn_id)
{
    if (btn_id >= NUM_BUTTON) return 0;
    return rest_led_counts[btn_id];
}

void app_set_rest_led_count(uint8_t btn_id, uint8_t count)
{
    if (btn_id >= NUM_BUTTON) return;
    rest_led_counts[btn_id] = count;
}

uint8_t app_get_effective_focus_leds(void)
{
    /* 若用户设置的值为0(未配置)，则回退到出厂默认值 */
    if (focus_led_counts[active_button_id] == 0) {
        return factory_focus_leds[active_button_id];
    }
    return focus_led_counts[active_button_id];
}

uint8_t app_get_effective_rest_leds(void)
{
    /* 若专注LED数量为0(未配置)，则休息LED也回退到出厂默认值 */
    /* 否则使用用户配置的休息LED数量，0表示单次模式(无休息阶段) */
    if (focus_led_counts[active_button_id] == 0) {
        return factory_rest_leds[active_button_id];
    }
    return rest_led_counts[active_button_id];
}

/* ==================== Flash持久化设置实现 ==================== */

/**
  * @brief  从Flash加载用户设置
  * @note   读取Flash中的设置数据，校验有效性：
  *         - 各LED数量不超过10
  *         - LED效果和声音开关值为0或1
  *         若校验失败则使用出厂默认值并写回Flash
  * @retval 无
  */
void settings_load(void)
{
    settings_t settings;

    /* 从Flash指定地址读取设置数据 */
    bsp_flash_read(FLASH_SETTINGS_ADDRESS, (uint32_t *)&settings, sizeof(settings_t));

    /* 校验数据有效性 */
    bool valid = true;
    for (uint8_t i = 0; i < NUM_BUTTON; i++) {
        if (settings.focus_led_counts[i] > 10) {
            valid = false;
            break;
        }
        if (settings.rest_led_counts[i] > 10) {
            valid = false;
            break;
        }
    }
    if (valid && settings.led_effect <= 1 && settings.sound_enabled <= 1) {
        /* 数据有效：应用Flash中的设置到 app_state */
        for (uint8_t i = 0; i < NUM_BUTTON; i++) {
            app_set_focus_led_count(i, settings.focus_led_counts[i]);
            app_set_rest_led_count(i, settings.rest_led_counts[i]);
        }
        app_set_led_effect(settings.led_effect);
        app_set_sound_enabled(settings.sound_enabled);
    } else {
        /* 数据无效(首次上电或Flash被擦除)：使用出厂默认值并写回Flash */
        for (uint8_t i = 0; i < NUM_BUTTON; i++) {
            app_set_focus_led_count(i, factory_focus_leds[i]);
            app_set_rest_led_count(i, factory_rest_leds[i]);
        }
        app_set_led_effect(LED_EFFECT_PROGRESS_BAR);
        app_set_sound_enabled(true);
        settings_save();
    }
}

/**
  * @brief  保存用户设置到Flash
  * @note   将当前LED配置、效果类型和声音开关打包写入Flash
  * @retval 无
  */
void settings_save(void)
{
    settings_t settings;
    for (uint8_t i = 0; i < NUM_BUTTON; i++) {
        settings.focus_led_counts[i] = app_get_focus_led_count(i);
        settings.rest_led_counts[i] = app_get_rest_led_count(i);
    }
    settings.led_effect = app_get_led_effect();
    settings.sound_enabled = app_is_sound_enabled();
    bsp_flash_write_page(FLASH_SETTINGS_ADDRESS, (uint32_t *)&settings);
}
