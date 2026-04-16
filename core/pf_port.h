/**
 * @file pf_port.h
 * @brief ProcessFramework 平台适配层接口
 *
 * 定义了框架与平台相关的操作接口，用户需要根据目标平台
 * 实现这些接口。框架提供以下默认实现：
 *   - ARM Cortex-M 裸机 (pf_port_baremetal.c)
 *   - FreeRTOS      (pf_port_freertos.c)
 *   - RT-Thread     (pf_port_rtt.c)
 *   - Windows模拟   (pf_port_win32.c)
 *
 * 使用方法：
 *   1. 选择一个平台实现文件加入编译
 *   2. 或者自行实现本文件中声明的所有函数
 */

#ifndef PF_PORT_H
#define PF_PORT_H

#include "pf_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================
 *  临界区管理
 * ======================================================================== */

/**
 * @brief 进入临界区 (禁用中断)
 *
 * 在裸机环境中通常通过禁用全局中断实现。
 * 在RTOS环境中通常通过获取互斥锁或禁用调度实现。
 *
 * @note 配对使用 PF_PORT_EXIT_CRITICAL()
 */
void pf_port_enter_critical(void);

/**
 * @brief 退出临界区 (恢复中断)
 *
 * 必须与 pf_port_enter_critical() 配对使用。
 */
void pf_port_exit_critical(void);

/**
 * @brief 保存中断状态并进入临界区
 *
 * 支持嵌套临界区的安全操作。
 *
 * @param state 用于保存中断状态的变量指针
 *
 * @note 配对使用 PF_PORT_RESTORE_CRITICAL()
 */
void pf_port_save_critical(uint32_t *state);

/**
 * @brief 恢复中断状态
 *
 * @param state 之前保存的中断状态
 */
void pf_port_restore_critical(uint32_t state);

/* ========================================================================
 *  系统滴答
 * ======================================================================== */

/**
 * @brief 获取当前系统滴答数
 *
 * 框架依赖此函数实现非阻塞延迟和超时计算。
 * 滴答频率由 pf_config_t::tick_rate_hz 指定。
 *
 * @return 当前滴答计数(单调递增)
 *
 * @note 裸机: 通常读取 SysTick->VAL 或自定义计数器
 *       RTOS:  通常调用 xTaskGetTickCount() 或 rt_tick_get()
 */
uint32_t pf_port_get_tick(void);

/* ========================================================================
 *  低功耗
 * ======================================================================== */

/**
 * @brief 进入低功耗等待
 *
 * 当所有进程都在等待时，调度器调用此函数。
 * 在裸机环境中通常实现为 WFI 指令(Cortex-M)。
 * 在RTOS环境中通常为空操作(由RTOS管理低功耗)。
 */
void pf_port_sleep(void);

/* ========================================================================
 *  调试输出
 * ======================================================================== */

/**
 * @brief 调试打印函数
 *
 * 框架内部调试信息的输出通道。
 * 可实现为 printf、RTT、UART 输出等。
 *
 * @param fmt 格式字符串
 * @param ... 可变参数
 */
void pf_port_debug_print(const char *fmt, ...);

#ifdef __cplusplus
}
#endif

#endif /* PF_PORT_H */
