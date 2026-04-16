/**
 * @file pf_timer.h
 * @brief 软件定时器接口
 *
 * 提供软件定时器功能，到期时向指定进程发送事件。
 * 定时器从静态内存池分配，支持单次和周期模式。
 */

#ifndef PF_TIMER_H
#define PF_TIMER_H

#include "pf_types.h"
#include "pf_config.h"
#include "pf_mem.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================
 *  定时器操作函数
 * ======================================================================== */

/**
 * @brief 初始化定时器模块
 *
 * @param timer_pool 定时器内存池指针
 */
void pf_timer_module_init(pf_mem_pool_t *timer_pool);

/**
 * @brief 创建软件定时器
 *
 * @param owner_pid 拥有者进程ID(到期时发送事件给此进程)
 * @param event_id  到期时发送的事件ID
 * @param period_ms 定时周期(毫秒)，0=单次模式
 * @return 定时器句柄指针，NULL 表示创建失败
 */
pf_timer_t* pf_timer_create(pf_pid_t owner_pid,
                              pf_event_id_t event_id,
                              uint32_t period_ms);

/**
 * @brief 启动定时器
 *
 * @param timer 定时器句柄
 * @return PF_OK 成功
 */
pf_err_t pf_timer_start(pf_timer_t *timer);

/**
 * @brief 停止定时器
 *
 * @param timer 定时器句柄
 * @return PF_OK 成功
 */
pf_err_t pf_timer_stop(pf_timer_t *timer);

/**
 * @brief 销毁定时器
 *
 * 停止并释放定时器资源。
 *
 * @param timer 定时器句柄
 */
void pf_timer_destroy(pf_timer_t *timer);

/**
 * @brief 检查并触发到期定时器
 *
 * 由调度器每轮 tick 时调用。
 *
 * @param current_tick 当前系统滴答数
 */
void pf_timer_check(uint32_t current_tick);

#ifdef __cplusplus
}
#endif

#endif /* PF_TIMER_H */
