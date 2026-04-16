/**
 * @file pf_macros.h
 * @brief 进程定义与控制流宏
 *
 * 提供进程函数定义和内部控制流所需的全部宏。
 * 这些宏基于 Duff's Device 技术实现协程语义。
 *
 * 使用示例:
 * @code
 *   PF_PROCESS(led_blink)
 *   {
 *       PF_BEGIN();
 *
 *       while (1) {
 *           LED_ON();
 *           PF_DELAY_MS(500);
 *           LED_OFF();
 *           PF_DELAY_MS(500);
 *       }
 *
 *       PF_END();
 *   }
 * @endcode
 *
 * @warning 进程函数中 yield/delay 后局部变量会丢失！
 *          需要保持的状态请使用 self->user_data 或参数槽位。
 * @warning 不可在 switch-case 内部使用 PF_BEGIN/PF_END。
 */

#ifndef PF_MACROS_H
#define PF_MACROS_H

#include "pf_types.h"
#include "pf_lc.h"
#include "pf_process.h"
#include "pf_scheduler.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================
 *  进程函数声明与定义
 * ======================================================================== */

/**
 * @brief 声明/定义进程入口函数
 *
 * @param name 函数名
 *
 * 使用示例:
 *   PF_PROCESS(my_process) { PF_BEGIN(); ... PF_END(); }
 */
#define PF_PROCESS(name)   pf_rc_t name(pf_process_t *self)

/* ========================================================================
 *  进程体开始与结束
 * ======================================================================== */

/**
 * @brief 进程体开始
 *
 * 必须放在进程函数的第一条可执行语句位置。
 * 内部展开为 switch-case 结构，实现断点恢复。
 *
 * @warning 进程函数中 PF_BEGIN() 之前不要有可执行语句
 */
#define PF_BEGIN()                                          \
    {                                                       \
        char _pf_yield_flag = 1;                            \
        PF_LC_RESUME(self->lc)

/**
 * @brief 进程体结束
 *
 * 必须放在进程函数的最后。
 * 进程执行到这里表示正常结束。
 */
#define PF_END()                                            \
        PF_LC_END(self->lc);                                \
        self->state = PF_STATE_ENDED;                       \
        return PF_RC_ENDED;                                 \
    }

/* ========================================================================
 *  进程控制流宏
 * ======================================================================== */

/**
 * @brief 让出CPU，允许其他进程运行
 *
 * 当前进程在下一轮调度时从 yield 处继续执行。
 *
 * @warning 局部变量在 yield 后会丢失
 */
#define PF_YIELD()                                          \
    do {                                                    \
        _pf_yield_flag = 0;                                 \
        PF_LC_SET(self->lc);                                \
        if (_pf_yield_flag == 0) {                          \
            self->state = PF_STATE_YIELDED;                 \
            return PF_RC_YIELDED;                           \
        }                                                   \
    } while(0)

/**
 * @brief 非阻塞延迟指定毫秒数
 *
 * 进程挂起指定时间，期间其他进程正常执行。
 * 延迟到期后进程从 delay 处继续执行。
 *
 * @param ms 延迟时间(毫秒)
 *
 * @warning 局部变量在 delay 后会丢失
 */
#define PF_DELAY_MS(ms)                                     \
    do {                                                    \
        self->wake_tick = pf_get_tick() +                   \
            ((uint32_t)(ms) * 1000 /                       \
             (g_sched_tick_rate ? g_sched_tick_rate : 1000)); \
        self->state = PF_STATE_WAITING;                     \
        PF_LC_SET(self->lc);                                \
        if (pf_get_tick() < self->wake_tick) {              \
            return PF_RC_WAITING;                           \
        }                                                   \
    } while(0)

/**
 * @brief 非阻塞延迟指定滴答数
 *
 * @param ticks 延迟时间(系统滴答数)
 */
#define PF_DELAY_TICKS(ticks)                               \
    do {                                                    \
        self->wake_tick = pf_get_tick() + (ticks);          \
        self->state = PF_STATE_WAITING;                     \
        PF_LC_SET(self->lc);                                \
        if (pf_get_tick() < self->wake_tick) {              \
            return PF_RC_WAITING;                           \
        }                                                   \
    } while(0)

/**
 * @brief 等待直到条件为真
 *
 * 每轮调度时检查条件，条件为真时继续执行。
 * 条件不满足时让出CPU（标记为 YIELDED 而非 WAITING），
 * 这样调度器下轮会再次检查。
 *
 * @param cond 条件表达式(每次调度时重新求值)
 *
 * @warning 条件中不要依赖局部变量(它们会丢失)
 */
#define PF_WAIT_UNTIL(cond)                                 \
    do {                                                    \
        PF_LC_SET(self->lc);                                \
        if (!(cond)) {                                      \
            self->state = PF_STATE_YIELDED;                 \
            return PF_RC_YIELDED;                           \
        }                                                   \
    } while(0)

/**
 * @brief 等待指定事件
 *
 * 阻塞当前进程直到收到指定ID的事件。
 *
 * @param evt_id  要等待的事件ID
 * @param out_evt 输出事件结构体指针(用于接收事件数据)
 */
#define PF_WAIT_EVENT(evt_id, out_evt)                      \
    do {                                                    \
        self->state = PF_STATE_WAIT_EVENT;                  \
        PF_LC_SET(self->lc);                                \
        if (!self->has_pending ||                           \
            self->pending_event.id != (evt_id)) {           \
            return PF_RC_WAITING;                           \
        }                                                   \
        *(out_evt) = self->pending_event;                   \
        self->has_pending = 0;                              \
        self->state = PF_STATE_READY;                       \
    } while(0)

/**
 * @brief 等待任意事件
 *
 * @param out_evt 输出事件结构体指针
 */
#define PF_WAIT_ANY_EVENT(out_evt)                          \
    do {                                                    \
        self->state = PF_STATE_WAIT_EVENT;                  \
        PF_LC_SET(self->lc);                                \
        if (!self->has_pending) {                           \
            return PF_RC_WAITING;                           \
        }                                                   \
        *(out_evt) = self->pending_event;                   \
        self->has_pending = 0;                              \
        self->state = PF_STATE_READY;                       \
    } while(0)

/* ========================================================================
 *  子进程操作宏
 * ======================================================================== */

/**
 * @brief 启动子进程并等待其完成
 *
 * 创建并启动子进程，当前进程阻塞直到子进程结束。
 * 子进程结束后自动销毁。
 *
 * @param entry   子进程入口函数
 * @param name    子进程名称
 * @param udata   用户数据指针
 *
 * @note 使用 self->spawn_pid 保存子进程ID，解决 yield 后局部变量丢失问题
 */
#define PF_SPAWN(entry, name, udata)                        \
    do {                                                    \
        self->spawn_pid = pf_process_create(                \
            (entry), (name), self->pid, (udata));            \
        if (self->spawn_pid != PF_PID_INVALID) {            \
            pf_process_start(self->spawn_pid);              \
            PF_WAIT_UNTIL(                                  \
                pf_process_get_state(self->spawn_pid)       \
                == PF_STATE_ENDED);                         \
            pf_process_destroy(self->spawn_pid);            \
            self->spawn_pid = PF_PID_INVALID;               \
        }                                                   \
    } while(0)

/**
 * @brief 启动子进程但不等待(并行执行)
 *
 * @param entry   子进程入口函数
 * @param name    子进程名称
 * @param udata   用户数据指针
 * @param out_pid 输出子进程ID变量名
 */
#define PF_SPAWN_PARALLEL(entry, name, udata, out_pid)      \
    do {                                                    \
        (out_pid) = pf_process_create(                      \
            (entry), (name), self->pid, (udata));            \
        if ((out_pid) != PF_PID_INVALID) {                  \
            pf_process_start((out_pid));                    \
        }                                                   \
    } while(0)

/**
 * @brief 等待指定子进程完成
 *
 * @param child_pid 子进程ID
 */
#define PF_WAIT_CHILD(child_pid)                            \
    PF_WAIT_UNTIL(                                          \
        pf_process_get_state(child_pid) == PF_STATE_ENDED)

/* ========================================================================
 *  进程退出与重启
 * ======================================================================== */

/**
 * @brief 立即退出当前进程
 *
 * @param code 结果码 (pf_result_t 枚举值)
 *
 * @note 最后的 } 关闭 PF_BEGIN 打开的外层 { 块
 */
#define PF_EXIT(code)                                       \
    self->result = (code);                                  \
    PF_LC_END(self->lc);                                    \
    self->state = PF_STATE_ENDED;                           \
    return PF_RC_EXITED;                                    \
    }

/**
 * @brief 重新启动当前进程
 *
 * 重置续延点，进程从 PF_BEGIN() 处重新开始执行。
 */
#define PF_RESTART()                                        \
    do {                                                    \
        PF_LC_INIT(self->lc);                               \
        self->state = PF_STATE_READY;                       \
        return PF_RC_YIELDED;                               \
    } while(0)

/* ========================================================================
 *  调度器滴答频率外部引用 (用于 PF_DELAY_MS 计算)
 * ======================================================================== */

/** 调度器内部滴答频率变量声明(在 pf_scheduler.c 中定义) */
extern uint32_t g_sched_tick_rate;

#ifdef __cplusplus
}
#endif

#endif /* PF_MACROS_H */
