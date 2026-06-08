/**
  ******************************************************************************
  * @file    main.c
  * @brief   主程序 - 程序入口、初始化、时间片调度与低功耗管理
  * @version 4.0
  * @date    2026-05-10
  * @note    - 程序入口、外设初始化、开机动画
  *          - 时间片调度器（函数指针表+循环）
  *          - 低功耗STOP模式管理（空闲超时/进入/唤醒恢复）
  *          业务逻辑模块：
  *          - app_state: 共享状态管理
  *          - mode_handler: 按键事件分发与模式处理
  *          - led: LED控制
  *          - timer: 软件定时器
  *          - piezo: 蜂鸣器控制
  *          - battery: 电池检测
  *          - button: 按键驱动
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "app_state.h"
#include "mode_handler.h"
#include "modes.h"
#include "led.h"
#include "timer.h"
#include "piezo.h"
#include "battery.h"
#include "button.h"
#include "py32f0xx_hal.h"

/* ==================== 调度器配置 ==================== */

#define TASK_COUNT  								5         		/**< 任务总数 */
#define TASK_INTERVAL_MS  					10        		/**< 默认任务调度间隔(ms) */
#define BATTERY_UPDATE_INTERVAL_MS  3000  				/**< 电池检测间隔(ms) */

/* ==================== 低功耗配置 ==================== */

#define IDLE_TIMEOUT_MS 30000       							/**< 空闲超时时间(ms)，30秒无操作后进入STOP低功耗模式 */

/* ==================== 任务ID枚举 ==================== */

/**
 * @brief 时间片调度系统中各任务的标识符
 * @note  索引与task_funcs/task_intervals数组对应
 */
typedef enum {
    TASK_BUTTON_SCAN,     /**< 按键扫描 */
    TASK_TIMER_UPDATE,    /**< 定时器更新 */
    TASK_LED_UPDATE,      /**< LED刷新 */
    TASK_PIEZO_UPDATE,    /**< 蜂鸣器更新 */
    TASK_BATTERY_UPDATE   /**< 电池检测 */
} task_id_t;

/* ==================== 时间片任务定义 ==================== */

/* 任务函数类型：统一签名 void func(uint32_t tick) */
typedef void (*task_func_t)(uint32_t);

/* 按键扫描：需要tick参数 */
static void task_button_scan(uint32_t tick) { button_update(tick); }
/* 定时器更新：需要tick参数 */
static void task_timer_update(uint32_t tick) { timer_update(tick); }
/* LED刷新：忽略tick参数 */
static void task_led_update(uint32_t tick) { (void)tick; led_update(); }
/* 蜂鸣器更新：忽略tick参数 */
static void task_piezo_update(uint32_t tick) { (void)tick; piezo_update(); }
/* 电池检测：忽略tick参数 */
static void task_battery_update(uint32_t tick) { (void)tick; battery_update(); }

/* 任务函数指针表，索引与 task_id_t 枚举对应 */
static const task_func_t task_funcs[TASK_COUNT] = {
    task_button_scan,      /* TASK_BUTTON_SCAN */
    task_timer_update,     /* TASK_TIMER_UPDATE */
    task_led_update,       /* TASK_LED_UPDATE */
    task_piezo_update,     /* TASK_PIEZO_UPDATE */
    task_battery_update,   /* TASK_BATTERY_UPDATE */
};

/* 任务调度间隔表(ms)，索引与 task_id_t 枚举对应 */
static const uint32_t task_intervals[TASK_COUNT] = {
    TASK_INTERVAL_MS,          /* 按键扫描：10ms */
    TASK_INTERVAL_MS,          /* 定时器更新：10ms */
    TASK_INTERVAL_MS,          /* LED刷新：10ms */
    TASK_INTERVAL_MS,          /* 蜂鸣器更新：10ms */
    BATTERY_UPDATE_INTERVAL_MS /* 电池检测：3000ms */
};

/* 任务时间戳数组，记录每个任务上次执行的时间点 */
static uint32_t task_timestamps[TASK_COUNT] = {0};

/* ==================== 前向声明 ==================== */

static void scheduler_init(void);
static void scheduler_update(void);
static void power_mgr_system_clock_config(void);
static void power_mgr_handle_idle(void);
static void power_mgr_enter_low_power(void);
static void power_mgr_wakeup(void);
static void Peripherals_Init(void);

/* ==================== 调度器接口实现 ==================== */

/**
 * @brief  初始化调度器
 * @note   所有任务时间戳归零，确保首次调度立即执行
 * @retval 无
 */
static void scheduler_init(void)
{
    for (uint8_t i = 0; i < TASK_COUNT; i++) {
        task_timestamps[i] = 0;
    }
}

/**
 * @brief  调度器更新(主循环调用)
 * @note   时间片调度：循环遍历所有任务，根据间隔决定是否执行
 *         状态机调度：根据当前模式分发到对应的处理函数
 * @retval 无
 */
static void scheduler_update(void)
{
    /* 获取当前系统时间(ms) */
    uint32_t tick = HAL_GetTick();
    app_set_system_tick(tick);

    /* 时间片调度：循环遍历所有任务，根据间隔决定是否执行 */
    for (uint8_t i = 0; i < TASK_COUNT; i++) {
        if (tick - task_timestamps[i] >= task_intervals[i]) {
            task_timestamps[i] = tick;
            task_funcs[i](tick);
        }
    }

    /* 状态机调度：根据当前模式分发到对应的处理函数 */
    switch (app_get_mode()) {
        case MODE_IDLE:
            power_mgr_handle_idle();
            break;
        case MODE_FOCUS:
            focus_mode_handle();
            app_set_idle_start_time(tick);
            break;
        case MODE_SETTING:
            setting_mode_handle();
            app_set_idle_start_time(tick);
            break;
        case MODE_FLASHLIGHT:
            flashlight_mode_handle();
            app_set_idle_start_time(tick);
            break;
    }
}

/* ==================== 系统时钟配置 ==================== */

/**
  * @brief  配置系统时钟为HSI 24MHz
  * @note   STOP模式唤醒后系统时钟降为HSI/8(3MHz)，需调用此函数恢复。
  *         HSE/LSI/LSE均关闭以降低功耗。
  * @retval 无
  */
static void power_mgr_system_clock_config(void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    /* 振荡器配置：开启HSI 24MHz，关闭HSE/LSI/LSE */
    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE | RCC_OSCILLATORTYPE_HSI | RCC_OSCILLATORTYPE_LSI | RCC_OSCILLATORTYPE_LSE;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.HSIDiv = RCC_HSI_DIV1;
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_24MHz;
    RCC_OscInitStruct.HSEState = RCC_HSE_BYPASS_DISABLE;
    RCC_OscInitStruct.LSIState = RCC_LSI_OFF;
    RCC_OscInitStruct.LSEState = RCC_LSE_OFF;
    HAL_RCC_OscConfig(&RCC_OscInitStruct);

    /* 时钟树配置：SYSCLK=HSI 24MHz，AHB/APB均不分频 */
    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK | RCC_CLOCKTYPE_PCLK1;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_HSISYS;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
    HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_0);
}

/**
 * @brief  IDLE模式处理函数
 * @note   1. 若声音切换反馈活跃，显示LED确认动画(非阻塞)
 *         2. 正常空闲：清空LED和蜂鸣器，检测空闲超时后进入STOP低功耗模式
 * @retval 无
 */
static void power_mgr_handle_idle(void)
{
    /* 检查声音切换反馈是否活跃 */
    if (app_is_sound_feedback_active()) {
        uint32_t elapsed = HAL_GetTick() - app_get_sound_feedback_time();
        if (elapsed < SOUND_FEEDBACK_DURATION_MS) {
            /* 反馈期间：根据声音状态决定显示方式 */
            if (!app_is_sound_enabled()) {
                /* 声音关闭：LED红色脉冲动画表示静音 */
                led_do_pulsing(LED_COLOR_RED);
            }
            /* 声音开启时蜂鸣器自行处理，不干扰LED */
            return;  /* 不清除LED、不停止蜂鸣器、不进入低功耗 */
        } else {
            /* 反馈结束，恢复正常IDLE处理 */
            app_set_sound_feedback_active(false);
            app_set_idle_start_time(HAL_GetTick());  /* 重置空闲计时 */
        }
    }

    led_clear_all();  /* 空闲时关闭所有LED */
    piezo_stop();     /* 确保蜂鸣器静音 */

    /* 空闲超过30秒，进入STOP模式以降低功耗，等待按键EXTI唤醒 */
    if (HAL_GetTick() - app_get_idle_start_time() >= IDLE_TIMEOUT_MS) {
        power_mgr_enter_low_power();
    }
}

/**
  * @brief  进入STOP低功耗模式
  * @note   STOP模式流程：
  *         1. 关闭蜂鸣器/LED/电池检测外设，降低功耗
  *         2. 暂停SysTick中断，防止周期性唤醒
  *         3. 调用HAL库进入STOP模式(WFI指令)，MCU挂起
  *         4. 按键EXTI中断触发后MCU唤醒，继续执行后续代码
  *         5. 唤醒后系统时钟降为HSI/8(3MHz)，需调用 power_mgr_wakeup() 恢复
  * @retval 无
  */
static void power_mgr_enter_low_power(void)
{
    /* 关闭外设以降低功耗 */
    piezo_deinit();
    led_deinit();
    battery_deinit();

    /* 暂停SysTick中断，防止在STOP期间唤醒MCU */
    HAL_SuspendTick();

    /* 进入STOP模式（低功耗调压器开启，WFE方式，事件唤醒） */
    /* 任意按键EXTI事件可唤醒MCU */
    HAL_PWR_EnterSTOPMode(PWR_LOWPOWERREGULATOR_ON, PWR_STOPENTRY_WFE);

    /* ===== 以下代码在唤醒后执行 ===== */
    /* STOP模式唤醒后，系统时钟自动降为HSI/8 (3MHz) */
    /* 必须先恢复系统时钟，再做其他操作 */
    power_mgr_wakeup();
}

/**
  * @brief  从STOP模式唤醒后的恢复处理
  * @note   恢复流程：
  *         1. 重新配置系统时钟为24MHz HSI
  *         2. 重置SysTick计数器并恢复滴答中断
  *         3. 重置空闲计时，避免立即再次进入低功耗
  *         4. 重新初始化所有外设(按键/LED/蜂鸣器/电池)
  *         5. 短延时等待外设稳定
  * @retval 无
  */
static void power_mgr_wakeup(void)
{
    /* 1. 重新配置系统时钟为24MHz HSI */
    power_mgr_system_clock_config();

    /* 2. 重新初始化SysTick（HAL_Init中配置的1ms周期） */
    /*    STOP模式后SysTick可能处于不确定状态，需要重新加载 */
    SysTick->VAL = 0;  /* 清零计数器，确保第一次中断周期正确 */
    HAL_ResumeTick();

    /* 3. 重置空闲计时，避免立即再次进入低功耗 */
    app_set_idle_start_time(HAL_GetTick());

    /* 4. 重新初始化外设 */
    led_init();
    button_init();
    piezo_init();
    battery_init();

    /* 5. 短延时等待外设稳定 */
    HAL_Delay(10);
}

/* ==================== 主程序 ==================== */

/**
  * @brief  主函数，程序入口
  * @note   初始化各模块后进入主循环，以1ms间隔调用 scheduler_update() 实现时间片调度
  * @retval 无返回值(嵌入式主函数)
  */
int main(void)
{
    /* HAL库初始化，配置SysTick为1ms中断 */
    HAL_Init();
    /* 配置系统时钟为HSI 24MHz */
    power_mgr_system_clock_config();
    /* 外设GPIO初始化(按键/LED/蜂鸣器/电池检测) */
    Peripherals_Init();

    /* 软件定时器初始化 */
    timer_init();

    /* 从Flash加载用户设置，若无效则使用出厂默认值 */
    settings_load();
    /* 初始化调度器，所有任务时间戳归零，确保首次调度立即执行 */
    scheduler_init();
    /* 初始化系统滴答为0 */
    app_set_system_tick(0);
    /* 初始化空闲计时 */
    app_set_idle_start_time(0);
    /* 注册按键回调函数，按键事件通过 mode_handler_callback 处理 */
    button_set_callback(mode_handler_callback);

    /* 开机提示：依次亮绿/红/蓝LED并播放对应频率蜂鸣音，共3次 */
    for (uint8_t i = 0; i < 3; i++) {
        led_set_intensity(255);
        led_set_color(LED_COLOR_GREEN >> (8 * i));  /* i=0绿, i=1红, i=2蓝 */
        led_update();
        tim_pwm_set_frequency(TIM1, TIM_CHANNEL_1, 3600 + (i * 400));
        tim_pwm_start(TIM1, TIM_CHANNEL_1);
        HAL_Delay(300);
        led_clear_all();
        led_update();
        tim_pwm_stop(TIM1, TIM_CHANNEL_1);
        HAL_Delay(300);
    }
    /* 确保LED和蜂鸣器处于关闭状态 */
    led_clear_all();
    piezo_stop();

    /* 使能按键事件：开机动画完成后才允许按键操作，防止上电误触发 */
    button_enable_events();

    /* 主循环：时间片+状态机架构的核心 */
    while (1)
    {
        scheduler_update();  /* 执行时间片任务调度和状态机处理 */
        HAL_Delay(1);        /* 1ms延时，控制主循环频率约1kHz */
    }
}

/**
  * @brief  外设初始化
  * @note   按顺序初始化按键、LED、蜂鸣器、电池检测模块
  * @retval 无
  */
static void Peripherals_Init(void)
{
    button_init();   /* 按键GPIO初始化，配置EXTI中断 */
    led_init();      /* LED GPIO初始化(WS2812/SK6812) */
    piezo_init();    /* 蜂鸣器PWM初始化 */
    battery_init();  /* 电池ADC初始化 */
}

/**
  * @brief  错误处理函数
  * @note   禁用全局中断后进入死循环，用于断言失败等严重错误
  * @retval 无
  */
void Error_Handler(void)
{
    __disable_irq();
    while (1)
    {
    }
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  断言失败回调
  * @param  file  源文件名
  * @param  line  行号
  * @retval 无
  */
void assert_failed(uint8_t *file, uint32_t line)
{
}
#endif
