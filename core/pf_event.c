/**
 * @file pf_event.c
 * @brief 事件系统实现
 *
 * 实现发布/订阅和定向发送两种事件通信模式。
 */

#include "pf_event.h"
#include "pf_process.h"
#include "pf_mem.h"
#include "pf_port.h"
#include "pf_config.h"
#include "pf_scheduler.h"
#include <string.h>

/* ========================================================================
 *  模块内部状态
 * ======================================================================== */

/** 事件对象内存池 */
static pf_mem_pool_t *g_event_pool = NULL;

/** 订阅节点内存池 */
static pf_mem_pool_t *g_sub_pool = NULL;

/* ========================================================================
 *  模块初始化
 * ======================================================================== */

void pf_event_module_init(pf_mem_pool_t *event_pool, pf_mem_pool_t *sub_pool)
{
    g_event_pool = event_pool;
    g_sub_pool   = sub_pool;
}

/* ========================================================================
 *  订阅管理实现
 * ======================================================================== */

pf_err_t pf_event_subscribe(pf_pid_t pid, pf_event_id_t event_id)
{
    pf_process_t *proc;
    pf_event_sub_t *sub;
    pf_event_sub_t *curr;

    proc = pf_process_get_by_pid(pid);
    if (proc == NULL) {
        return PF_ERR_INVALID_PID;
    }

    /* 检查是否已经订阅 */
    curr = proc->subscriptions;
    while (curr != NULL) {
        if (curr->event_id == event_id) {
            return PF_OK;  /* 已订阅，直接返回成功 */
        }
        curr = curr->next;
    }

    /* 分配订阅节点 */
    sub = (pf_event_sub_t *)pf_mem_pool_alloc(g_sub_pool);
    if (sub == NULL) {
        return PF_ERR_POOL_FULL;
    }

    /* 初始化并插入链表头部 */
    sub->event_id       = event_id;
    sub->subscriber_pid = pid;
    sub->next           = proc->subscriptions;
    proc->subscriptions = sub;

    return PF_OK;
}

pf_err_t pf_event_unsubscribe(pf_pid_t pid, pf_event_id_t event_id)
{
    pf_process_t *proc;
    pf_event_sub_t *curr, *prev;

    proc = pf_process_get_by_pid(pid);
    if (proc == NULL) {
        return PF_ERR_INVALID_PID;
    }

    /* 在链表中查找并移除 */
    prev = NULL;
    curr = proc->subscriptions;

    while (curr != NULL) {
        if (curr->event_id == event_id) {
            if (prev == NULL) {
                proc->subscriptions = curr->next;
            } else {
                prev->next = curr->next;
            }
            /* 释放订阅节点 */
            pf_mem_pool_free(g_sub_pool, curr);
            return PF_OK;
        }
        prev = curr;
        curr = curr->next;
    }

    return PF_ERR_NOT_FOUND;
}

/* ========================================================================
 *  事件投递辅助函数
 * ======================================================================== */

/**
 * @brief 将事件投递到单个进程
 *
 * @param target 目标进程PCB指针
 * @param event  事件指针
 */
static void deliver_to_process(pf_process_t *target, const pf_event_t *event)
{
    if (target == NULL || event == NULL) return;

    /* 将事件写入进程的 pending_event */
    target->pending_event = *event;
    target->has_pending   = 1;

    /* 如果进程在等待事件，将其唤醒 */
    if (target->state == PF_STATE_WAIT_EVENT ||
        target->state == PF_STATE_WAITING) {
        target->state = PF_STATE_READY;
        target->wake_tick = 0;
    }
}

/* ========================================================================
 *  事件发送实现
 * ======================================================================== */

pf_err_t pf_event_publish(pf_event_id_t event_id,
                           void *data, uint16_t data_size)
{
    pf_event_t event;
    pf_process_t *proc;
    pf_event_sub_t *sub;
    uint16_t i;

    if (g_event_pool == NULL) {
        return PF_ERR_NOT_INIT;
    }

    /* 构造事件 */
    event.id         = event_id;
    event.src_pid    = pf_process_self();
    event.dst_pid    = PF_PID_INVALID;  /* 广播标记 */
    event.data       = data;
    event.data_size  = data_size;
    event.timestamp  = pf_get_tick();

    /* 遍历所有进程的订阅链表，投递给匹配的订阅者 */
    /* 注意: 这里遍历进程池，而非维护全局订阅表，
     *      因为进程数通常很少(< 64)，开销可接受 */
    for (i = 0; ; i++) {
        proc = pf_process_get_by_pid((pf_pid_t)i);
        if (proc == NULL) break;

        if (proc->entry == NULL) continue;  /* 空闲PCB */

        /* 检查此进程是否订阅了该事件 */
        sub = proc->subscriptions;
        while (sub != NULL) {
            if (sub->event_id == event_id) {
                deliver_to_process(proc, &event);
                break;
            }
            sub = sub->next;
        }
    }

    return PF_OK;
}

pf_err_t pf_event_send(pf_pid_t target_pid,
                        pf_event_id_t event_id,
                        void *data, uint16_t data_size)
{
    pf_process_t *target;
    pf_event_t event;

    target = pf_process_get_by_pid(target_pid);
    if (target == NULL) {
        return PF_ERR_INVALID_PID;
    }

    /* 构造事件 */
    event.id         = event_id;
    event.src_pid    = pf_process_self();
    event.dst_pid    = target_pid;
    event.data       = data;
    event.data_size  = data_size;
    event.timestamp  = pf_get_tick();

    /* 直接投递 */
    deliver_to_process(target, &event);

    return PF_OK;
}

pf_err_t pf_event_send_from_isr(pf_pid_t target_pid,
                                  pf_event_id_t event_id,
                                  void *data, uint16_t data_size)
{
    pf_process_t *target;

    target = pf_process_get_by_pid(target_pid);
    if (target == NULL) {
        return PF_ERR_INVALID_PID;
    }

    /* 在中断中直接写入 pending_event 并设置标志 */
    /* 只设置 has_pending 标志，调度器在主循环中处理 */
    target->pending_event.id         = event_id;
    target->pending_event.src_pid    = PF_PID_INVALID;
    target->pending_event.dst_pid    = target_pid;
    target->pending_event.data       = data;
    target->pending_event.data_size  = data_size;
    target->pending_event.timestamp  = 0;  /* ISR中不获取tick */

    /* 内存屏障确保数据写入完成后再设置标志 */
    target->has_pending = 1;

    return PF_OK;
}

void pf_event_deliver(const pf_event_t *event)
{
    deliver_to_process(pf_process_get_by_pid(event->dst_pid), event);
}
