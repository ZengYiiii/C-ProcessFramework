/**
 * @file pf_port_freertos.c
 * @brief FreeRTOS 平台适配实现
 *
 * 将框架的平台接口映射到 FreeRTOS API。
 */

#include "pf_port.h"
#include "FreeRTOS.h"
#include "task.h"

/* ========================================================================
 *  临界区管理 (FreeRTOS 实现)
 * ======================================================================== */

void pf_port_enter_critical(void)
{
    taskENTER_CRITICAL();
}

void pf_port_exit_critical(void)
{
    taskEXIT_CRITICAL();
}

void pf_port_save_critical(uint32_t *state)
{
    *state = taskENTER_CRITICAL_FROM_ISR();
}

void pf_port_restore_critical(uint32_t state)
{
    taskEXIT_CRITICAL_FROM_ISR(state);
}

/* ========================================================================
 *  系统滴答 (FreeRTOS 实现)
 * ======================================================================== */

uint32_t pf_port_get_tick(void)
{
    return (uint32_t)xTaskGetTickCount();
}

/* ========================================================================
 *  低功耗等待 (FreeRTOS 实现)
 * ======================================================================== */

void pf_port_sleep(void)
{
    /* FreeRTOS 环境下由 RTOS 管理低功耗，无需额外操作 */
    taskYIELD();
}

/* ========================================================================
 *  调试输出
 * ======================================================================== */

void pf_port_debug_print(const char *fmt, ...)
{
    /* 用户可在此实现 FreeRTOS 下的调试输出 */
    (void)fmt;
}

/* ========================================================================
 *  断言处理
 * ======================================================================== */

void pf_assert_fail(const char *file, int line, const char *cond)
{
    (void)file; (void)line; (void)cond;
    configASSERT(0);
}
