/**
 * @file pf_port_rtt.c
 * @brief RT-Thread 平台适配实现
 *
 * 将框架的平台接口映射到 RT-Thread API。
 */

#include "pf_port.h"
#include <rtthread.h>

/* ========================================================================
 *  临界区管理 (RT-Thread 实现)
 * ======================================================================== */

void pf_port_enter_critical(void)
{
    rt_enter_critical();
}

void pf_port_exit_critical(void)
{
    rt_exit_critical();
}

void pf_port_save_critical(uint32_t *state)
{
    *state = rt_hw_interrupt_disable();
}

void pf_port_restore_critical(uint32_t state)
{
    rt_hw_interrupt_enable(state);
}

/* ========================================================================
 *  系统滴答 (RT-Thread 实现)
 * ======================================================================== */

uint32_t pf_port_get_tick(void)
{
    return (uint32_t)rt_tick_get();
}

/* ========================================================================
 *  低功耗等待 (RT-Thread 实现)
 * ======================================================================== */

void pf_port_sleep(void)
{
    rt_thread_yield();
}

/* ========================================================================
 *  调试输出 (RT-Thread 实现)
 * ======================================================================== */

void pf_port_debug_print(const char *fmt, ...)
{
    /* 使用 RT-Thread 的 rt_kprintf */
    (void)fmt;
}

/* ========================================================================
 *  断言处理
 * ======================================================================== */

void pf_assert_fail(const char *file, int line, const char *cond)
{
    (void)file; (void)line; (void)cond;
    rt_kprintf("[PF_ASSERT] %s:%d: %s\n", file, line, cond);
    RT_ASSERT(0);
}
