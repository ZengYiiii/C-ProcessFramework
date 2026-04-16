/**
 * @file pf_process.c
 * @brief 进程生命周期管理实现
 *
 * 实现进程的创建、启动、暂停、恢复、销毁等操作，
 * 以及进程树(父子关系)的维护。
 */

#include "pf_process.h"
#include "pf_mem.h"
#include "pf_port.h"
#include "pf_config.h"
#include <string.h>

/* ========================================================================
 *  内部全局变量 (由调度器模块初始化)
 * ======================================================================== */

/** 进程池指针(由 pf_scheduler 初始化时设置) */
static pf_process_t *g_process_pool = NULL;

/** 最大进程数 */
static uint16_t g_max_processes = 0;

/** 当前运行的进程ID */
static pf_pid_t g_current_pid = PF_PID_INVALID;

/* ========================================================================
 *  内部函数
 * ======================================================================== */

/**
 * @brief 初始化进程管理模块
 *
 * 由 pf_scheduler 在 pf_init 时调用。
 *
 * @param pool    进程池数组指针
 * @param max_num 最大进程数
 */
void pf_process_module_init(pf_process_t *pool, uint16_t max_num)
{
    uint16_t i;

    g_process_pool = pool;
    g_max_processes = max_num;

    /* 初始化所有PCB为空闲状态 */
    for (i = 0; i < max_num; i++) {
        pool[i].pid   = i;
        pool[i].state = PF_STATE_ENDED;  /* ENDED 表示PCB空闲可用 */
        pool[i].parent_pid   = PF_PID_ROOT;
        pool[i].first_child  = PF_PID_INVALID;
        pool[i].next_sibling = PF_PID_INVALID;
        pool[i].entry        = NULL;
        pool[i].name         = NULL;
        pool[i].user_data    = NULL;
        pool[i].lc           = 0;
        pool[i].priority     = 128;  /* 默认中等优先级 */
        pool[i].wake_tick    = 0;
        pool[i].result       = PF_RESULT_OK;
        pool[i].child_count  = 0;
        pool[i].subscriptions = NULL;
        pool[i].param_count  = 0;
        pool[i].has_pending  = 0;
    }
}

/**
 * @brief 设置当前运行的进程ID
 *
 * 由调度器在调度进程前调用。
 */
void pf_process_set_current(pf_pid_t pid)
{
    g_current_pid = pid;
}

/* ========================================================================
 *  进程生命周期实现
 * ======================================================================== */

pf_pid_t pf_process_create(pf_process_func_t entry,
                            const char *name,
                            pf_pid_t parent_pid,
                            void *user_data)
{
    pf_process_t *proc;
    pf_pid_t pid;
    uint16_t i;

    if (entry == NULL) {
        return PF_PID_INVALID;
    }

    /* 查找空闲的PCB (state == ENDED 表示空闲) */
    proc = NULL;
    for (i = 0; i < g_max_processes; i++) {
        if (g_process_pool[i].state == PF_STATE_ENDED && g_process_pool[i].entry == NULL) {
            proc = &g_process_pool[i];
            break;
        }
    }

    if (proc == NULL) {
        return PF_PID_INVALID;  /* 进程池已满 */
    }

    pid = proc->pid;

    /* 初始化 PCB */
    proc->entry        = entry;
    proc->name         = name;
    proc->parent_pid   = parent_pid;
    proc->user_data    = user_data;
    proc->lc           = 0;
    proc->state        = PF_STATE_CREATED;
    proc->result       = PF_RESULT_OK;
    proc->priority     = 128;
    proc->wake_tick    = 0;
    proc->first_child  = PF_PID_INVALID;
    proc->next_sibling = PF_PID_INVALID;
    proc->child_count  = 0;
    proc->subscriptions = NULL;
    proc->param_count  = 0;
    proc->has_pending  = 0;

    /* 清零参数槽位 */
    memset(proc->params, 0, sizeof(proc->params));

    /* 建立父子关系 */
    if (parent_pid != PF_PID_ROOT) {
        pf_process_t *parent = pf_process_get_by_pid(parent_pid);
        if (parent != NULL) {
            /* 将新进程插入父进程的子进程链表头部 */
            proc->next_sibling = parent->first_child;
            parent->first_child = pid;
            parent->child_count++;
        } else {
            /* 父进程不存在，仍创建但无父子关系 */
            proc->parent_pid = PF_PID_ROOT;
        }
    }

    return pid;
}

pf_err_t pf_process_start(pf_pid_t pid)
{
    pf_process_t *proc = pf_process_get_by_pid(pid);
    if (proc == NULL) {
        return PF_ERR_INVALID_PID;
    }

    if (proc->state != PF_STATE_CREATED && proc->state != PF_STATE_PAUSED) {
        return PF_ERR_INVALID_STATE;
    }

    proc->state = PF_STATE_READY;

    /* 由调度器在下一轮将其加入就绪队列 */
    return PF_OK;
}

pf_err_t pf_process_pause(pf_pid_t pid)
{
    pf_process_t *proc = pf_process_get_by_pid(pid);
    if (proc == NULL) {
        return PF_ERR_INVALID_PID;
    }

    /* 只有运行中和就绪状态的进程可以暂停 */
    if (proc->state != PF_STATE_READY &&
        proc->state != PF_STATE_YIELDED &&
        proc->state != PF_STATE_RUNNING &&
        proc->state != PF_STATE_WAITING &&
        proc->state != PF_STATE_WAIT_EVENT) {
        return PF_ERR_INVALID_STATE;
    }

    proc->state = PF_STATE_PAUSED;
    return PF_OK;
}

pf_err_t pf_process_resume(pf_pid_t pid)
{
    return pf_process_start(pid);
}

pf_err_t pf_process_destroy(pf_pid_t pid)
{
    pf_process_t *proc = pf_process_get_by_pid(pid);
    pf_process_t *parent;
    pf_pid_t child_pid, next_pid;
    pf_pid_t *sibling_ptr;

    if (proc == NULL) {
        return PF_ERR_INVALID_PID;
    }

    /* 递归销毁所有子进程 */
    child_pid = proc->first_child;
    while (child_pid != PF_PID_INVALID) {
        pf_process_t *child = pf_process_get_by_pid(child_pid);
        if (child != NULL) {
            next_pid = child->next_sibling;
            pf_process_destroy(child_pid);
            child_pid = next_pid;
        } else {
            break;
        }
    }

    /* 从父进程的子进程链表中移除自身 */
    if (proc->parent_pid != PF_PID_ROOT) {
        parent = pf_process_get_by_pid(proc->parent_pid);
        if (parent != NULL) {
            /* 在兄弟链表中查找并移除 */
            sibling_ptr = &parent->first_child;
            while (*sibling_ptr != PF_PID_INVALID) {
                if (*sibling_ptr == pid) {
                    *sibling_ptr = proc->next_sibling;
                    parent->child_count--;
                    break;
                }
                sibling_ptr = &pf_process_get_by_pid(*sibling_ptr)->next_sibling;
            }
        }
    }

    /* 向父进程发送子进程退出事件 */
    if (proc->parent_pid != PF_PID_ROOT) {
        extern pf_err_t pf_event_send(pf_pid_t, pf_event_id_t, void *, uint16_t);
        pf_event_send(proc->parent_pid, PF_EVENT_CHILD_EXIT, &pid, sizeof(pid));
    }

    /* 释放订阅 */
    proc->subscriptions = NULL;

    /* 标记PCB为空闲 */
    proc->state = PF_STATE_ENDED;
    proc->entry = NULL;  /* entry=NULL 表示PCB完全空闲 */

    return PF_OK;
}

/* ========================================================================
 *  进程状态查询实现
 * ======================================================================== */

pf_state_t pf_process_get_state(pf_pid_t pid)
{
    pf_process_t *proc = pf_process_get_by_pid(pid);
    if (proc == NULL) {
        return PF_STATE_ENDED;
    }
    return proc->state;
}

pf_result_t pf_process_get_result(pf_pid_t pid)
{
    pf_process_t *proc = pf_process_get_by_pid(pid);
    if (proc == NULL) {
        return PF_RESULT_ERROR;
    }
    return proc->result;
}

pf_pid_t pf_process_self(void)
{
    return g_current_pid;
}

pf_process_t* pf_process_get_by_pid(pf_pid_t pid)
{
    if (pid >= g_max_processes || g_process_pool == NULL) {
        return NULL;
    }
    return &g_process_pool[pid];
}

pf_err_t pf_process_set_priority(pf_pid_t pid, uint8_t priority)
{
    pf_process_t *proc = pf_process_get_by_pid(pid);
    if (proc == NULL) {
        return PF_ERR_INVALID_PID;
    }
    proc->priority = priority;
    return PF_OK;
}

/* ========================================================================
 *  进程树遍历实现
 * ======================================================================== */

pf_pid_t pf_process_first_child(pf_pid_t pid)
{
    pf_process_t *proc = pf_process_get_by_pid(pid);
    if (proc == NULL) {
        return PF_PID_INVALID;
    }
    return proc->first_child;
}

pf_pid_t pf_process_next_sibling(pf_pid_t pid)
{
    pf_process_t *proc = pf_process_get_by_pid(pid);
    if (proc == NULL) {
        return PF_PID_INVALID;
    }
    return proc->next_sibling;
}

pf_pid_t pf_process_find_by_name(const char *name)
{
    uint16_t i;

    if (name == NULL || g_process_pool == NULL) {
        return PF_PID_INVALID;
    }

    for (i = 0; i < g_max_processes; i++) {
        if (g_process_pool[i].name != NULL &&
            g_process_pool[i].entry != NULL) {  /* entry非空表示PCB在使用 */
            /* 简单字符串比较 */
            const char *a = g_process_pool[i].name;
            const char *b = name;
            int match = 1;
            while (*a && *b) {
                if (*a++ != *b++) { match = 0; break; }
            }
            if (match && *a == *b) {
                return (pf_pid_t)i;
            }
        }
    }

    return PF_PID_INVALID;
}
