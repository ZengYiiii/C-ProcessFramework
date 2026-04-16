/**
 * @file pf_port_baremetal.c
 * @brief ARM Cortex-M 裸机平台适配实现
 *
 * 适用于 ARM Cortex-M0/M3/M4/M7 裸机环境。
 * 使用 CMSIS 标准接口。
 *
 * 使用前提:
 *   - 包含 CMSIS 头文件 (core_cm0.h / core_cm3.h / core_cm4.h 等)
 *   - SysTick 已配置为 tick_rate_hz 频率中断
 */

#include "pf_port.h"

/* 根据编译器包含对应的 CMSIS 头文件 */
#ifdef __CC_ARM
    /* Keil MDK-ARM */
    #include <cmsis_compiler.h>
#elif defined(__GNUC__)
    /* GCC ARM */
    #include <cmsis_gcc.h>
#endif

/* ========================================================================
 *  临界区管理 (Cortex-M 实现)
 * ======================================================================== */

/**
 * @brief 进入临界区 - 禁用全局中断
 *
 * 通过设置 PRIMASK 寄存器禁用中断。
 * Cortex-M 上仅需一条指令，效率极高。
 */
void pf_port_enter_critical(void)
{
    __disable_irq();
}

/**
 * @brief 退出临界区 - 恢复全局中断
 */
void pf_port_exit_critical(void)
{
    __enable_irq();
}

/**
 * @brief 保存中断状态并进入临界区
 *
 * 支持嵌套临界区: 先保存当前 PRIMASK，再禁用中断。
 *
 * @param state 保存 PRIMASK 寄存器值
 */
void pf_port_save_critical(uint32_t *state)
{
    *state = __get_PRIMASK();
    __disable_irq();
}

/**
 * @brief 恢复中断状态
 *
 * @param state 之前保存的 PRIMASK 值
 */
void pf_port_restore_critical(uint32_t state)
{
    __set_PRIMASK(state);
}

/* ========================================================================
 *  系统滴答 (Cortex-M 实现)
 * ======================================================================== */

/**
 * @brief 滴答计数器
 *
 * 在 SysTick 中断中递增，需要用户在 SysTick_Handler 中
 * 调用 pf_systick_inc()。
 */
static volatile uint32_t g_systick_count = 0;

/**
 * @brief SysTick 中断增量函数
 *
 * 用户应在 SysTick_Handler 中调用此函数：
 * @code
 *   void SysTick_Handler(void) {
 *       pf_systick_inc();
 *   }
 * @endcode
 */
void pf_systick_inc(void)
{
    g_systick_count++;
}

/**
 * @brief 获取系统滴答数
 *
 * @return 当前滴答计数
 */
uint32_t pf_port_get_tick(void)
{
    return g_systick_count;
}

/* ========================================================================
 *  低功耗等待 (Cortex-M 实现)
 * ======================================================================== */

/**
 * @brief 进入 WFI 低功耗模式
 *
 * Cortex-M 的 WFI (Wait For Interrupt) 指令暂停 CPU 执行，
 * 直到下一个中断到来。显著降低功耗。
 */
void pf_port_sleep(void)
{
    __WFI();
}

/* ========================================================================
 *  调试输出 (裸机实现 - 使用 ITM 或空操作)
 * ======================================================================== */

/**
 * @brief 调试打印 (ITM 或自定义实现)
 *
 * 默认为空操作。用户可通过以下方式实现:
 *   1. ITM/SWO: 通过调试探针输出
 *   2. UART:  通过串口输出
 *   3. RTT:   通过 SEGGER RTT 输出
 */
void pf_port_debug_print(const char *fmt, ...)
{
    (void)fmt;
    /* 用户在此实现调试输出 */
}

/* ========================================================================
 *  断言处理
 * ======================================================================== */

/**
 * @brief 断言失败处理 (裸机)
 *
 * 默认进入死循环，可通过调试器查看调用栈定位问题。
 */
void pf_assert_fail(const char *file, int line, const char *cond)
{
    (void)file; (void)line; (void)cond;

    /* 禁用中断并进入死循环 */
    __disable_irq();
    while (1) {
        /* 可在此加入LED闪烁等视觉反馈 */
    }
}
