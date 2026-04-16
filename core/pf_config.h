/**
 * @file pf_config.h
 * @brief ProcessFramework 编译时配置
 *
 * 用户可以根据目标平台的资源情况修改此文件中的配置。
 * 所有配置项都有默认值，无需修改即可使用。
 *
 * @note 此文件应在编译前根据目标平台调整参数
 */

#ifndef PF_CONFIG_H
#define PF_CONFIG_H

/* ========================================================================
 *  资源限制配置
 * ======================================================================== */

/**
 * @brief 每个进程的最大参数槽位数量
 *
 * 每个进程可以携带的参数数量，直接影响PCB大小。
 * 范围: 2~16，推荐: 4~8
 * 每个槽位占用 sizeof(pf_param_t) ≈ 12 字节
 */
#ifndef PF_CONFIG_MAX_PARAMS
#define PF_CONFIG_MAX_PARAMS        4
#endif

/**
 * @brief 调度优先级级数
 *
 * 优先级队列的数量。0为最高优先级。
 * 范围: 1~32，推荐: 4~8
 */
#ifndef PF_CONFIG_PRIORITY_LEVELS
#define PF_CONFIG_PRIORITY_LEVELS   4
#endif

/**
 * @brief 默认最大进程数
 *
 * 如果用户未通过 pf_config_t 指定，则使用此默认值。
 */
#ifndef PF_CONFIG_DEFAULT_MAX_PROCESSES
#define PF_CONFIG_DEFAULT_MAX_PROCESSES  16
#endif

/**
 * @brief 默认最大事件数
 */
#ifndef PF_CONFIG_DEFAULT_MAX_EVENTS
#define PF_CONFIG_DEFAULT_MAX_EVENTS     16
#endif

/**
 * @brief 默认最大订阅数
 */
#ifndef PF_CONFIG_DEFAULT_MAX_SUBSCRIPTIONS
#define PF_CONFIG_DEFAULT_MAX_SUBSCRIPTIONS  32
#endif

/**
 * @brief 默认最大定时器数
 */
#ifndef PF_CONFIG_DEFAULT_MAX_TIMERS
#define PF_CONFIG_DEFAULT_MAX_TIMERS     8
#endif

/**
 * @brief 默认滴答频率 (Hz)
 */
#ifndef PF_CONFIG_DEFAULT_TICK_RATE
#define PF_CONFIG_DEFAULT_TICK_RATE      1000
#endif

/* ========================================================================
 *  功能开关
 * ======================================================================== */

/**
 * @brief 是否启用进程名称
 *
 * 启用后进程调试信息中会显示名称字符串。
 * 关闭可节省少量Flash(名称字符串不占用RAM)。
 * 推荐: 调试阶段启用，发布版本可关闭
 */
#ifndef PF_CONFIG_USE_NAMES
#define PF_CONFIG_USE_NAMES          1
#endif

/**
 * @brief 是否启用统计信息
 *
 * 启用后框架会跟踪各种运行统计(pf_stats_t)。
 * 关闭可节省少量RAM和CPU周期。
 */
#ifndef PF_CONFIG_ENABLE_STATS
#define PF_CONFIG_ENABLE_STATS       1
#endif

/**
 * @brief 是否启用软件定时器模块
 *
 * 如果不需要软件定时器功能，可关闭以节省Flash和RAM。
 */
#ifndef PF_CONFIG_ENABLE_TIMER
#define PF_CONFIG_ENABLE_TIMER       1
#endif

/**
 * @brief 是否启用参数传递模块
 *
 * 如果不需要进程间参数传递，可关闭。
 * 关闭后每个PCB不包含 params 数组，可节省显著RAM。
 */
#ifndef PF_CONFIG_ENABLE_PARAM
#define PF_CONFIG_ENABLE_PARAM       1
#endif

/* ========================================================================
 *  调试配置
 * ======================================================================== */

/**
 * @brief 是否启用断言检查
 *
 * 启用后框架会检查参数有效性和内部一致性。
 * 发布版本可关闭以节省Flash。
 */
#ifndef PF_CONFIG_ENABLE_ASSERT
#define PF_CONFIG_ENABLE_ASSERT      1
#endif

/**
 * @brief 断言宏
 *
 * 用户可自定义断言行为。默认使用条件检查。
 */
#if PF_CONFIG_ENABLE_ASSERT
    #define PF_ASSERT(cond)                                                      \
        do {                                                                     \
            if (!(cond)) {                                                       \
                pf_assert_fail(__FILE__, __LINE__, #cond);                       \
            }                                                                    \
        } while(0)
#else
    #define PF_ASSERT(cond) ((void)0)
#endif

/**
 * @brief 断言失败处理函数声明
 *
 * 用户应在应用层实现此函数(或使用 pf_port.h 中的默认实现)。
 *
 * @param file  源文件名
 * @param line  行号
 * @param cond  失败的条件表达式字符串
 */
void pf_assert_fail(const char *file, int line, const char *cond);

#endif /* PF_CONFIG_H */
