/**
 * @file pf_port_win32.c
 * @brief Windows 平台适配实现
 *
 * 用于在 PC 上进行开发调试和运行测试。
 * 使用 Windows API 模拟嵌入式平台的接口。
 */

#include "pf_port.h"
#include <windows.h>
#include <stdio.h>
#include <stdarg.h>

/* ========================================================================
 *  临界区管理 (Windows 实现)
 * ======================================================================== */

/** Windows 临界区对象 */
static CRITICAL_SECTION g_critical_section;

/** 临界区初始化标志 */
static int g_critical_initialized = 0;

/**
 * @brief 确保临界区已初始化
 */
static void ensure_critical_init(void)
{
    if (!g_critical_initialized) {
        InitializeCriticalSection(&g_critical_section);
        g_critical_initialized = 1;
    }
}

void pf_port_enter_critical(void)
{
    ensure_critical_init();
    EnterCriticalSection(&g_critical_section);
}

void pf_port_exit_critical(void)
{
    ensure_critical_init();
    LeaveCriticalSection(&g_critical_section);
}

void pf_port_save_critical(uint32_t *state)
{
    ensure_critical_init();
    /* Windows CRITICAL_SECTION 支持嵌套，直接进入即可 */
    *state = 0;
    EnterCriticalSection(&g_critical_section);
}

void pf_port_restore_critical(uint32_t state)
{
    (void)state;
    ensure_critical_init();
    LeaveCriticalSection(&g_critical_section);
}

/* ========================================================================
 *  系统滴答 (Windows 实现)
 * ======================================================================== */

/** 模拟滴答起始时间 */
static uint32_t g_sim_tick_rate = 1000;  /* 默认1000Hz */

void pf_port_win32_set_tick_rate(uint32_t rate_hz)
{
    g_sim_tick_rate = rate_hz;
}

/**
 * @brief 获取模拟的系统滴答数
 *
 * 使用 GetTickCount64 模拟嵌入式平台的滴答计数器。
 * GetTickCount64 返回系统启动后的毫秒数。
 *
 * @return 模拟滴答数
 */
uint32_t pf_port_get_tick(void)
{
    return (uint32_t)GetTickCount64();
}

/* ========================================================================
 *  低功耗等待 (Windows 实现)
 * ======================================================================== */

/**
 * @brief 模拟低功耗等待
 *
 * 在 Windows 上使用 Sleep(1) 模拟，让出 CPU 时间片。
 */
void pf_port_sleep(void)
{
    Sleep(1);
}

/* ========================================================================
 *  调试输出 (Windows 实现)
 * ======================================================================== */

/**
 * @brief 调试打印到控制台
 */
void pf_port_debug_print(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    vprintf(fmt, args);
    va_end(args);
}

/* ========================================================================
 *  断言处理
 * ======================================================================== */

/**
 * @brief 断言失败处理
 */
void pf_assert_fail(const char *file, int line, const char *cond)
{
    fprintf(stderr, "[PF_ASSERT] %s:%d: %s\n", file, line, cond);

    /* Windows 调试时触发断点 */
    DebugBreak();

    /* 终止程序 */
    ExitProcess(1);
}
