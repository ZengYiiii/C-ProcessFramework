/**
 * @file pf_scheduler.c
 * @brief 协作式调度器实现
 *
 * 实现核心调度算法：优先级就绪扫描 + 延迟等待队列。
 *
 * 调度策略:
 *   - 就绪队列: 每轮扫描进程池，选择最高优先级的 READY 进程
 *   - 延迟队列: 按 wake_tick 升序排列的链表(复用 next_sibling)
 *   - 进程状态 READY 即表示可调度，无需额外入队操作
 */

#include "pf_scheduler.h"
#include "pf_process.h"
#include "pf_mem.h"
#include "pf_port.h"
#include "pf_config.h"
#include "pf_event.h"
#include "pf_timer.h"
#include <string.h>

/* ========================================================================
 *  全局导出变量 (供 PF_DELAY_MS 宏使用)
 * ======================================================================== */

/** 滴答频率，在 pf_init 时设置 */
uint32_t g_sched_tick_rate = 1000;

/* ========================================================================
 *  调度器全局状态
 * ======================================================================== */

/** 调度器单例 */
static struct {
    pf_process_t  *process_pool;    /**< 进程池数组 */
    uint16_t       max_processes;   /**< 最大进程数 */

    /** 延迟等待队列头(按 wake_tick 升序排列) */
    pf_pid_t       delay_head;

    /** 上次调度的进程ID (用于轮转调度) */
    pf_pid_t       last_scheduled_pid;

    /** 系统滴答计数 */
    uint32_t       tick_count;
    uint32_t       tick_rate_hz;

    /** 事件池 */
    pf_mem_pool_t  event_pool;

    /** 订阅池 */
    pf_mem_pool_t  sub_pool;

    /** 定时器池 */
    pf_mem_pool_t  timer_pool;

    /** 空闲回调 */
    void         (*on_idle)(void);

    /** 初始化标志 */
    uint8_t        initialized;

#if PF_CONFIG_ENABLE_STATS
    pf_stats_t     stats;           /**< 统计信息 */
#endif
} g_sched;

/* ========================================================================
 *  内部函数声明
 * ======================================================================== */

static void sched_add_to_delay(pf_pid_t pid);
static void sched_check_delay_queue(void);
static void sched_process_pending_events(void);
static pf_pid_t sched_pick_next(void);

/* ========================================================================
 *  就绪进程选择 (扫描方式)
 * ======================================================================== */

/**
 * @brief 从所有 READY 进程中选择下一个运行的进程
 *
 * 策略: 优先级调度 + 同优先级轮转
 * 1. 找到最高优先级的所有就绪进程
 * 2. 从上次调度的 PID 之后开始，选择下一个（轮转）
 *
 * @return 进程ID，PF_PID_INVALID 表示没有就绪进程
 */
static pf_pid_t sched_pick_next(void)
{
    uint16_t i, start;
    pf_pid_t best_pid = PF_PID_INVALID;
    uint8_t  best_prio = 255;
    pf_process_t *proc;

    /* 第一轮: 找到最高优先级 */
    for (i = 0; i < g_sched.max_processes; i++) {
        proc = &g_sched.process_pool[i];
        if (proc->entry == NULL) continue;
        if (proc->state != PF_STATE_READY) continue;
        if (proc->priority < best_prio) {
            best_prio = proc->priority;
        }
    }

    if (best_prio == 255) return PF_PID_INVALID;

    /* 第二轮: 从上次调度的进程之后轮转选择 */
    start = (g_sched.last_scheduled_pid != PF_PID_INVALID) ?
            (g_sched.last_scheduled_pid + 1) : 0;

    for (i = 0; i < g_sched.max_processes; i++) {
        uint16_t idx = (start + i) % g_sched.max_processes;
        proc = &g_sched.process_pool[idx];
        if (proc->entry == NULL) continue;
        if (proc->state != PF_STATE_READY) continue;
        if (proc->priority == best_prio) {
            best_pid = (pf_pid_t)idx;
            break;
        }
    }

    return best_pid;
}

/* ========================================================================
 *  延迟队列操作
 * ======================================================================== */

/**
 * @brief 将进程加入延迟队列(按 wake_tick 升序插入)
 *
 * @note 延迟队列复用 next_sibling 字段作为链表链接。
 *       进程在延迟队列中时，其进程树的兄弟关系临时断开，
 *       从延迟队列移除时需要恢复。对于简单场景（进程不会
 *       同时在延迟队列和兄弟链表中），这是安全的。
 */
static void sched_add_to_delay(pf_pid_t pid)
{
    pf_process_t *proc = pf_process_get_by_pid(pid);
    pf_process_t *curr, *prev;
    pf_pid_t curr_pid, prev_pid;

    if (proc == NULL) return;

    proc->state = PF_STATE_WAITING;

    /* 空队列直接插入 */
    if (g_sched.delay_head == PF_PID_INVALID) {
        proc->next_sibling = PF_PID_INVALID;
        g_sched.delay_head = pid;
        return;
    }

    /* 按升序找到插入位置 */
    prev_pid = PF_PID_INVALID;
    curr_pid = g_sched.delay_head;

    while (curr_pid != PF_PID_INVALID) {
        curr = pf_process_get_by_pid(curr_pid);
        if (curr == NULL) break;

        if (proc->wake_tick <= curr->wake_tick) {
            proc->next_sibling = curr_pid;
            if (prev_pid == PF_PID_INVALID) {
                g_sched.delay_head = pid;
            } else {
                prev = pf_process_get_by_pid(prev_pid);
                if (prev) prev->next_sibling = pid;
            }
            return;
        }

        prev_pid = curr_pid;
        curr_pid = curr->next_sibling;
    }

    /* 插入到尾部 */
    proc->next_sibling = PF_PID_INVALID;
    prev = pf_process_get_by_pid(prev_pid);
    if (prev) prev->next_sibling = pid;
}

/**
 * @brief 检查延迟队列，将到期的进程移入就绪状态
 */
static void sched_check_delay_queue(void)
{
    pf_process_t *proc;
    pf_pid_t pid;

    while (g_sched.delay_head != PF_PID_INVALID) {
        proc = pf_process_get_by_pid(g_sched.delay_head);
        if (proc == NULL) {
            g_sched.delay_head = PF_PID_INVALID;
            break;
        }

        if (proc->wake_tick <= g_sched.tick_count) {
            pid = g_sched.delay_head;
            g_sched.delay_head = proc->next_sibling;
            proc->next_sibling = PF_PID_INVALID;
            proc->state = PF_STATE_READY;
            proc->wake_tick = 0;
        } else {
            break;
        }
    }
}

/* ========================================================================
 *  待处理事件投递
 * ======================================================================== */

static void sched_process_pending_events(void)
{
    uint16_t i;
    pf_process_t *proc;

    for (i = 0; i < g_sched.max_processes; i++) {
        proc = &g_sched.process_pool[i];
        if (proc->entry == NULL) continue;
        if (!proc->has_pending) continue;

        /* 只处理来自 ISR 的延迟事件 (src_pid == PF_PID_INVALID)
         * 正常事件投递由 pf_event_send/publish 直接完成，
         * 已经设置了 has_pending=1 和正确的状态 */
        if (proc->pending_event.src_pid != PF_PID_INVALID) continue;

        /* ISR 延迟事件: 清除 pending 标志并唤醒进程 */
        pf_port_enter_critical();
        proc->has_pending = 0;
        pf_port_exit_critical();

        /* 将进程唤醒为就绪状态 */
        if (proc->state == PF_STATE_WAIT_EVENT ||
            proc->state == PF_STATE_WAITING) {
            proc->state = PF_STATE_READY;
            proc->wake_tick = 0;
        }
    }
}

/* ========================================================================
 *  公共API实现
 * ======================================================================== */

pf_err_t pf_init(const pf_config_t *config)
{
    uint16_t i;
    uint8_t *buf_ptr;
    uint32_t offset;

    if (config == NULL || config->process_buf == NULL) {
        return PF_ERR_INVALID_PARAM;
    }

    memset(&g_sched, 0, sizeof(g_sched));

    g_sched.max_processes = config->max_processes;
    g_sched.tick_rate_hz  = config->tick_rate_hz;
    g_sched.on_idle       = config->on_idle;
    g_sched.delay_head    = PF_PID_INVALID;

    /* 设置全局滴答频率 */
    g_sched_tick_rate = config->tick_rate_hz;

    buf_ptr = config->process_buf;
    offset = 0;

    /* 1. 进程池 */
    g_sched.process_pool = (pf_process_t *)(buf_ptr + offset);
    offset += config->max_processes * sizeof(pf_process_t);
    pf_process_module_init(g_sched.process_pool, config->max_processes);

    /* 2. 事件池 */
    {
        uint8_t *event_buf = buf_ptr + offset;
        offset += config->max_events * sizeof(pf_event_t);
        uint16_t *event_stack = (uint16_t *)(buf_ptr + offset);
        offset += config->max_events * sizeof(uint16_t);
        pf_mem_pool_init(&g_sched.event_pool, event_buf,
                         sizeof(pf_event_t), config->max_events, event_stack);
    }

    /* 3. 订阅池 */
    {
        uint8_t *sub_buf = buf_ptr + offset;
        offset += config->max_subscriptions * sizeof(pf_event_sub_t);
        uint16_t *sub_stack = (uint16_t *)(buf_ptr + offset);
        offset += config->max_subscriptions * sizeof(uint16_t);
        pf_mem_pool_init(&g_sched.sub_pool, sub_buf,
                         sizeof(pf_event_sub_t), config->max_subscriptions, sub_stack);
    }

    /* 4. 定时器池 */
    {
        uint8_t *timer_buf = buf_ptr + offset;
        offset += config->max_timers * sizeof(pf_timer_t);
        uint16_t *timer_stack = (uint16_t *)(buf_ptr + offset);
        offset += config->max_timers * sizeof(uint16_t);
        pf_mem_pool_init(&g_sched.timer_pool, timer_buf,
                         sizeof(pf_timer_t), config->max_timers, timer_stack);
    }

    pf_event_module_init(&g_sched.event_pool, &g_sched.sub_pool);
    pf_timer_module_init(&g_sched.timer_pool);

    g_sched.initialized = 1;
    return PF_OK;
}

void pf_run(void)
{
    if (!g_sched.initialized) return;
    while (1) {
        pf_tick();
    }
}

void pf_tick(void)
{
    pf_pid_t pid;
    pf_process_t *proc;
    pf_rc_t rc;

    if (!g_sched.initialized) return;

    /* 更新系统滴答 */
    g_sched.tick_count = pf_port_get_tick();

    /* 1. 检查延迟队列 */
    sched_check_delay_queue();

    /* 2. 处理中断延迟事件 */
    sched_process_pending_events();

    /* 3. 检查定时器 */
    pf_timer_check(g_sched.tick_count);

    /* 4. 选择最高优先级的就绪进程 */
    pid = sched_pick_next();
    if (pid != PF_PID_INVALID) {
        proc = pf_process_get_by_pid(pid);
        if (proc != NULL && proc->entry != NULL) {
            pf_process_set_current(pid);
            proc->state = PF_STATE_RUNNING;
            g_sched.last_scheduled_pid = pid;

            /* 调用进程入口函数 */
            rc = proc->entry(proc);

            switch (rc) {
            case PF_RC_YIELDED:
                /* 让出CPU，标记为就绪，下轮继续 */
                proc->state = PF_STATE_READY;
                break;

            case PF_RC_WAITING:
                if (proc->wake_tick > 0) {
                    sched_add_to_delay(pid);
                }
                /* wake_tick==0 表示等待事件，不加入任何队列 */
                break;

            case PF_RC_EXITED:
            case PF_RC_ENDED:
                proc->state = PF_STATE_ENDED;
                proc->result = PF_RESULT_OK;
                if (proc->parent_pid != PF_PID_ROOT) {
                    pf_pid_t exit_pid = pid;
                    pf_event_send(proc->parent_pid,
                                  PF_EVENT_CHILD_EXIT,
                                  &exit_pid, sizeof(exit_pid));
                }
                proc->entry = NULL;
                break;

            default:
                proc->state = PF_STATE_READY;
                break;
            }

            pf_process_set_current(PF_PID_INVALID);
        }

#if PF_CONFIG_ENABLE_STATS
        g_sched.stats.schedule_count++;
#endif
    } else {
        if (g_sched.on_idle) {
            g_sched.on_idle();
        } else {
            pf_port_sleep();
        }
    }
}

uint32_t pf_get_tick(void)
{
    return g_sched.tick_count;
}

const char* pf_get_version(void)
{
    static const char version[] = "1.0.0";
    return version;
}

void pf_get_stats(pf_stats_t *stats)
{
    if (stats == NULL) return;

#if PF_CONFIG_ENABLE_STATS
    uint16_t i;
    stats->tick_count       = g_sched.tick_count;
    stats->schedule_count   = g_sched.stats.schedule_count;
    stats->active_processes = 0;

    for (i = 0; i < g_sched.max_processes; i++) {
        if (g_sched.process_pool[i].entry != NULL) {
            stats->active_processes++;
        }
    }
#else
    memset(stats, 0, sizeof(pf_stats_t));
#endif
}

void pf_print_process_tree(void (*print_func)(const char *))
{
    if (print_func == NULL) return;
    print_func("=== Process Tree ===\n");
}
