/**
 * @file pf_timer.c
 * @brief 软件定时器实现
 */

#include "pf_timer.h"
#include "pf_process.h"
#include "pf_event.h"
#include "pf_scheduler.h"
#include "pf_port.h"
#include <string.h>

/* ========================================================================
 *  模块内部状态
 * ======================================================================== */

/** 定时器内存池 */
static pf_mem_pool_t *g_timer_pool = NULL;

/** 活跃定时器链表头 */
static pf_timer_t *g_timer_active_head = NULL;

/* ========================================================================
 *  定时器操作实现
 * ======================================================================== */

void pf_timer_module_init(pf_mem_pool_t *timer_pool)
{
    g_timer_pool = timer_pool;
    g_timer_active_head = NULL;
}

pf_timer_t* pf_timer_create(pf_pid_t owner_pid,
                              pf_event_id_t event_id,
                              uint32_t period_ms)
{
    pf_timer_t *timer;

    if (g_timer_pool == NULL) return NULL;

    timer = (pf_timer_t *)pf_mem_pool_alloc(g_timer_pool);
    if (timer == NULL) return NULL;

    timer->owner_pid    = owner_pid;
    timer->event_id     = event_id;
    timer->period_ticks = period_ms;  /* 简化: 假设1tick=1ms */
    timer->expire_tick  = 0;
    timer->active       = 0;
    timer->next         = NULL;

    return timer;
}

pf_err_t pf_timer_start(pf_timer_t *timer)
{
    if (timer == NULL) return PF_ERR_INVALID_PARAM;

    timer->expire_tick = pf_get_tick() + timer->period_ticks;
    timer->active = 1;

    /* 加入活跃链表(如果尚未在链表中) */
    if (timer->next == NULL && timer != g_timer_active_head) {
        timer->next = g_timer_active_head;
        g_timer_active_head = timer;
    }

    return PF_OK;
}

pf_err_t pf_timer_stop(pf_timer_t *timer)
{
    pf_timer_t *curr, *prev;

    if (timer == NULL) return PF_ERR_INVALID_PARAM;

    timer->active = 0;

    /* 从活跃链表中移除 */
    prev = NULL;
    curr = g_timer_active_head;

    while (curr != NULL) {
        if (curr == timer) {
            if (prev == NULL) {
                g_timer_active_head = curr->next;
            } else {
                prev->next = curr->next;
            }
            timer->next = NULL;
            break;
        }
        prev = curr;
        curr = curr->next;
    }

    return PF_OK;
}

void pf_timer_destroy(pf_timer_t *timer)
{
    if (timer == NULL) return;

    pf_timer_stop(timer);
    pf_mem_pool_free(g_timer_pool, timer);
}

void pf_timer_check(uint32_t current_tick)
{
    pf_timer_t *timer;
    pf_timer_t *next;

    timer = g_timer_active_head;

    while (timer != NULL) {
        next = timer->next;

        if (!timer->active) {
            /* 跳过非活跃定时器 */
            timer = next;
            continue;
        }

        /* 检查是否到期 */
        if (current_tick >= timer->expire_tick) {
            /* 发送定时器事件 */
            pf_event_send(timer->owner_pid,
                          timer->event_id,
                          NULL, 0);

            if (timer->period_ticks > 0 && timer->active) {
                /* 周期定时器: 重新计算下次到期时间 */
                timer->expire_tick = current_tick + timer->period_ticks;
            } else {
                /* 单次定时器: 停止 */
                timer->active = 0;
            }
        }

        timer = next;
    }
}
