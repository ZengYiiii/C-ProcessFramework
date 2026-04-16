/**
 * @file pf_event.h
 * @brief 事件系统接口
 *
 * 提供发布/订阅和定向发送两种事件通信模式：
 *   - 发布/订阅: 进程订阅感兴趣的事件ID，发布时所有订阅者收到
 *   - 定向发送:  直接向指定进程发送事件
 *   - 中断安全:  从ISR发送事件使用延迟投递机制
 */

#ifndef PF_EVENT_H
#define PF_EVENT_H

#include "pf_types.h"
#include "pf_config.h"
#include "pf_mem.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================
 *  事件系统初始化 (内部函数)
 * ======================================================================== */

/**
 * @brief 初始化事件系统模块
 *
 * 由 pf_init() 内部调用，用户不需要直接调用。
 *
 * @param event_pool 事件对象内存池
 * @param sub_pool   订阅节点内存池
 */
void pf_event_module_init(pf_mem_pool_t *event_pool, pf_mem_pool_t *sub_pool);

/* ========================================================================
 *  事件订阅
 * ======================================================================== */

/**
 * @brief 订阅事件
 *
 * 进程订阅后，当有该ID的事件被发布时，进程会收到通知。
 *
 * @param pid      订阅者进程ID
 * @param event_id 事件ID
 * @return PF_OK 成功, PF_ERR_POOL_FULL 订阅池已满
 */
pf_err_t pf_event_subscribe(pf_pid_t pid, pf_event_id_t event_id);

/**
 * @brief 取消订阅
 *
 * @param pid      订阅者进程ID
 * @param event_id 事件ID
 * @return PF_OK 成功, PF_ERR_NOT_FOUND 未找到该订阅
 */
pf_err_t pf_event_unsubscribe(pf_pid_t pid, pf_event_id_t event_id);

/* ========================================================================
 *  事件发送
 * ======================================================================== */

/**
 * @brief 发布事件 (所有订阅者都会收到)
 *
 * @param event_id  事件ID
 * @param data      事件数据指针
 * @param data_size 数据大小(字节)
 * @return PF_OK 成功, PF_ERR_POOL_FULL 事件池满
 *
 * @note data 指针的生命周期由发送方负责管理
 */
pf_err_t pf_event_publish(pf_event_id_t event_id,
                           void *data, uint16_t data_size);

/**
 * @brief 定向发送事件给指定进程
 *
 * @param target_pid 目标进程ID
 * @param event_id   事件ID
 * @param data       事件数据指针
 * @param data_size  数据大小(字节)
 * @return PF_OK 成功
 */
pf_err_t pf_event_send(pf_pid_t target_pid,
                        pf_event_id_t event_id,
                        void *data, uint16_t data_size);

/**
 * @brief 从中断中安全地发送事件
 *
 * 使用延迟投递机制：在中断中仅设置标志，在下次 pf_tick() 时
 * 由调度器主循环完成实际投递。
 *
 * @param target_pid 目标进程ID
 * @param event_id   事件ID
 * @param data       事件数据指针
 * @param data_size  数据大小(字节)
 * @return PF_OK 成功, PF_ERR_INVALID_PID 进程无效
 */
pf_err_t pf_event_send_from_isr(pf_pid_t target_pid,
                                  pf_event_id_t event_id,
                                  void *data, uint16_t data_size);

/**
 * @brief 投递事件到目标进程 (内部函数)
 *
 * 由调度器调用，将事件投递到目标进程的 pending_event。
 *
 * @param event 要投递的事件指针
 */
void pf_event_deliver(const pf_event_t *event);

#ifdef __cplusplus
}
#endif

#endif /* PF_EVENT_H */
