/**
 * @file pf_scheduler.h
 * @brief 协作式调度器接口
 *
 * 调度器管理所有进程的执行顺序，采用优先级调度算法：
 *   - 多级就绪队列 (每个优先级一个FIFO队列)
 *   - 延迟等待队列 (按唤醒时间排序的链表)
 *   - 协作式调度 (进程主动让出CPU)
 *
 * 使用方式:
 *   - 裸机: 调用 pf_run() 进入主循环(永不返回)
 *   - RTOS: 周期性调用 pf_tick() 执行一轮调度
 */

#ifndef PF_SCHEDULER_H
#define PF_SCHEDULER_H

#include "pf_types.h"
#include "pf_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================
 *  框架初始化
 * ======================================================================== */

/**
 * @brief 初始化框架
 *
 * 必须在所有其他API之前调用。初始化调度器、内存池、事件系统等。
 *
 * @param config 框架配置指针(内容会被拷贝，config变量可在调用后释放)
 * @return PF_OK 成功, 其他见 pf_err_t
 */
pf_err_t pf_init(const pf_config_t *config);

/* ========================================================================
 *  调度器主函数
 * ======================================================================== */

/**
 * @brief 启动调度器主循环 (裸机环境)
 *
 * 此函数进入无限循环，不断执行进程调度。
 * 在裸机环境中通常在 main() 函数最后调用。
 *
 * @note 此函数永不返回
 * @code
 *   int main(void) {
 *       pf_init(&config);
 *       pf_process_create(main_proc, "main", PF_PID_ROOT, NULL);
 *       pf_run();  // 永不返回
 *   }
 * @endcode
 */
void pf_run(void);

/**
 * @brief 执行一轮调度 (RTOS环境)
 *
 * 在RTOS任务中周期性调用，每调用一次执行一轮完整的调度。
 *
 * @code
 *   void rtos_task(void *arg) {
 *       pf_init(&config);
 *       while (1) {
 *           pf_tick();
 *           vTaskDelay(1);
 *       }
 *   }
 * @endcode
 */
void pf_tick(void);

/* ========================================================================
 *  系统信息
 * ======================================================================== */

/**
 * @brief 获取当前系统滴答数
 * @return 滴答计数(单调递增)
 */
uint32_t pf_get_tick(void);

/**
 * @brief 获取框架版本字符串
 * @return 版本字符串，如 "1.0.0"
 */
const char* pf_get_version(void);

/**
 * @brief 获取框架运行统计信息
 * @param stats 输出统计信息结构体指针
 */
void pf_get_stats(pf_stats_t *stats);

/**
 * @brief 打印进程树 (调试用)
 *
 * @param print_func 打印函数指针(如 printf)，NULL 则不输出
 */
void pf_print_process_tree(void (*print_func)(const char *));

#ifdef __cplusplus
}
#endif

#endif /* PF_SCHEDULER_H */
