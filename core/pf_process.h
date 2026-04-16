/**
 * @file pf_process.h
 * @brief 进程生命周期管理接口
 *
 * 提供进程的创建、启动、暂停、恢复、销毁等生命周期管理，
 * 以及进程树的遍历操作。
 *
 * 进程通过父子关系形成树结构:
 *   - 根进程: parent_pid == PF_PID_ROOT
 *   - 子进程: parent_pid == 父进程的 pid
 *   - 兄弟链表: first_child / next_sibling
 */

#ifndef PF_PROCESS_H
#define PF_PROCESS_H

#include "pf_types.h"
#include "pf_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================
 *  进程生命周期函数
 * ======================================================================== */

/**
 * @brief 创建一个新进程
 *
 * 从进程池中分配一个 PCB 并初始化。
 * 创建后进程处于 PF_STATE_CREATED 状态，需要调用 pf_process_start 启动。
 *
 * @param entry      进程入口函数
 * @param name       进程名称(调试用，可为NULL)
 * @param parent_pid 父进程ID，PF_PID_ROOT 表示根进程
 * @param user_data  用户自定义数据指针，可通过 self->user_data 访问
 * @return 新进程的ID，PF_PID_INVALID 表示创建失败(进程池已满)
 */
pf_pid_t pf_process_create(pf_process_func_t entry,
                            const char *name,
                            pf_pid_t parent_pid,
                            void *user_data);

/**
 * @brief 启动一个已创建的进程
 *
 * 将进程从 CREATED 状态转换为 READY 状态，加入调度就绪队列。
 *
 * @param pid 进程ID
 * @return PF_OK 成功, 其他见 pf_err_t
 */
pf_err_t pf_process_start(pf_pid_t pid);

/**
 * @brief 暂停一个运行中的进程
 *
 * 进程暂停后不会参与调度，但保持所有状态。
 * 可通过 pf_process_resume 恢复运行。
 *
 * @param pid 进程ID
 * @return PF_OK 成功, 其他见 pf_err_t
 */
pf_err_t pf_process_pause(pf_pid_t pid);

/**
 * @brief 恢复一个已暂停的进程
 *
 * @param pid 进程ID
 * @return PF_OK 成功, 其他见 pf_err_t
 */
pf_err_t pf_process_resume(pf_pid_t pid);

/**
 * @brief 终止一个进程及其所有子进程
 *
 * 递归销毁目标进程及其所有子进程。
 * 销毁后进程PCB回到进程池，可供重新分配。
 * 如果被销毁进程有父进程，会向父进程发送 PF_EVENT_CHILD_EXIT 事件。
 *
 * @param pid 进程ID
 * @return PF_OK 成功, 其他见 pf_err_t
 */
pf_err_t pf_process_destroy(pf_pid_t pid);

/* ========================================================================
 *  进程状态查询
 * ======================================================================== */

/**
 * @brief 获取进程状态
 *
 * @param pid 进程ID
 * @return 进程状态，PF_STATE_ENDED 表示无效ID
 */
pf_state_t pf_process_get_state(pf_pid_t pid);

/**
 * @brief 获取进程结果码
 *
 * 仅在进程结束后有效(状态为 PF_STATE_ENDED)。
 *
 * @param pid 进程ID
 * @return 结果码
 */
pf_result_t pf_process_get_result(pf_pid_t pid);

/**
 * @brief 获取当前正在运行的进程ID
 *
 * 仅在进程函数内部调用有效。
 *
 * @return 当前进程ID，PF_PID_INVALID 表示无进程运行
 */
pf_pid_t pf_process_self(void);

/**
 * @brief 根据进程ID获取进程控制块指针
 *
 * @param pid 进程ID
 * @return 进程控制块指针，NULL 表示无效ID
 *
 * @note 此函数供框架内部模块使用
 */
pf_process_t* pf_process_get_by_pid(pf_pid_t pid);

/**
 * @brief 设置进程优先级
 *
 * @param pid      进程ID
 * @param priority 优先级 (0=最高, 255=最低)
 * @return PF_OK 成功, 其他见 pf_err_t
 */
pf_err_t pf_process_set_priority(pf_pid_t pid, uint8_t priority);

/* ========================================================================
 *  进程树遍历
 * ======================================================================== */

/**
 * @brief 获取进程的第一个子进程ID
 *
 * @param pid 进程ID
 * @return 第一个子进程ID，PF_PID_INVALID 表示无子进程
 */
pf_pid_t pf_process_first_child(pf_pid_t pid);

/**
 * @brief 获取进程的下一个兄弟进程ID
 *
 * @param pid 进程ID
 * @return 下一个兄弟进程ID，PF_PID_INVALID 表示无更多兄弟
 */
pf_pid_t pf_process_next_sibling(pf_pid_t pid);

/**
 * @brief 根据名称查找进程
 *
 * @param name 进程名称
 * @return 匹配的进程ID，PF_PID_INVALID 表示未找到
 */
pf_pid_t pf_process_find_by_name(const char *name);

/* ========================================================================
 *  内部函数 (供调度器调用)
 * ======================================================================== */

/**
 * @brief 初始化进程管理模块 (由 pf_init 内部调用)
 * @param pool    进程池数组
 * @param max_num 最大进程数
 */
void pf_process_module_init(pf_process_t *pool, uint16_t max_num);

/**
 * @brief 设置当前运行的进程ID (由调度器调用)
 * @param pid 当前进程ID
 */
void pf_process_set_current(pf_pid_t pid);

/* ========================================================================
 *  系统保留事件ID
 * ======================================================================== */

#define PF_EVENT_CHILD_EXIT     ((pf_event_id_t)1)   /**< 子进程退出事件 */
#define PF_EVENT_DESTROY        ((pf_event_id_t)2)   /**< 进程即将被销毁 */
#define PF_EVENT_TIMER          ((pf_event_id_t)3)   /**< 定时器到期事件 */
#define PF_EVENT_MSG            ((pf_event_id_t)4)   /**< 通用消息事件 */

#ifdef __cplusplus
}
#endif

#endif /* PF_PROCESS_H */
