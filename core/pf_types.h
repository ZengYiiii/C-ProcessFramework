/**
 * @file pf_types.h
 * @brief ProcessFramework 基础类型定义
 *
 * 定义了框架中使用的所有基础数据类型，包括：
 * - 进程ID、状态码、错误码等枚举
 * - 进程控制块(PCB)
 * - 事件结构体
 * - 参数结构体
 * - 配置结构体
 *
 * @note 本文件是所有其他模块的基础依赖，不可包含其他pf_*.h头文件
 */

#ifndef PF_TYPES_H
#define PF_TYPES_H

#include <stdint.h>
#include <stddef.h>
#include "pf_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================
 *  版本信息
 * ======================================================================== */

#define PF_VERSION_MAJOR    1       /**< 主版本号 */
#define PF_VERSION_MINOR    0       /**< 次版本号 */
#define PF_VERSION_PATCH    0       /**< 修订号 */

/* ========================================================================
 *  编译器适配
 * ======================================================================== */

/** 编译器无关的 inline 关键字 */
#ifndef PF_INLINE
    #ifdef _MSC_VER
        #define PF_INLINE __inline
    #elif defined(__GNUC__) || defined(__CC_ARM)
        #define PF_INLINE static inline
    #else
        #define PF_INLINE static
    #endif
#endif

/** 编译器无关的对齐属性 */
#ifndef PF_ALIGN
    #define PF_ALIGN(n) __attribute__((aligned(n)))
#endif

/** 未使用变量标记，消除编译器警告 */
#ifndef PF_UNUSED
    #define PF_UNUSED(x) ((void)(x))
#endif

/** 弱符号定义，允许用户覆盖 */
#ifndef PF_WEAK
    #define PF_WEAK __attribute__((weak))
#endif

/* ========================================================================
 *  进程ID类型
 * ======================================================================== */

/**
 * @brief 进程ID类型
 *
 * 每个进程实例拥有全局唯一的ID。
 * 有效范围: 0 ~ (PF_MAX_PROCESSES - 1)
 * 特殊值: PF_PID_INVALID 表示无效ID
 */
typedef uint16_t pf_pid_t;

#define PF_PID_INVALID      ((pf_pid_t)0xFFFF)  /**< 无效进程ID */
#define PF_PID_ROOT         ((pf_pid_t)0xFFFE)  /**< 根进程标记(用作parent_pid表示无父进程) */

/* ========================================================================
 *  事件ID类型
 * ======================================================================== */

/**
 * @brief 事件ID类型
 *
 * 用户自定义事件ID，从 PF_EVENT_USER_START 开始分配。
 * 系统保留 0~63，用户可用 64~65535。
 */
typedef uint16_t pf_event_id_t;

#define PF_EVENT_ANY        ((pf_event_id_t)0)      /**< 匹配任意事件 */
#define PF_EVENT_USER_START ((pf_event_id_t)64)     /**< 用户事件ID起始值 */

/* ========================================================================
 *  局部续延类型 (Duff's Device 核心)
 * ======================================================================== */

/**
 * @brief 局部续延类型 (Local Continuation)
 *
 * 存储进程函数中 switch-case 的恢复点行号。
 * 每个进程仅需 2 字节存储续延状态。
 */
typedef uint16_t pf_lc_t;

/* ========================================================================
 *  进程状态枚举
 * ======================================================================== */

/**
 * @brief 进程生命周期状态
 *
 * 状态转换图:
 *   CREATED → READY → RUNNING ⇄ YIELDED
 *                      ↓          ↑
 *                    WAITING ─────┘
 *                      ↓
 *                    PAUSED → READY (恢复)
 *                      ↓
 *                    ENDED
 */
typedef enum pf_state {
    PF_STATE_CREATED = 0,   /**< 已创建，尚未启动 */
    PF_STATE_READY,         /**< 就绪，等待调度器调度 */
    PF_STATE_RUNNING,       /**< 正在执行(调度器调用中) */
    PF_STATE_YIELDED,       /**< 已让出CPU，下一轮继续 */
    PF_STATE_WAITING,       /**< 等待中(延迟或条件) */
    PF_STATE_WAIT_EVENT,    /**< 等待特定事件 */
    PF_STATE_PAUSED,        /**< 已暂停，可被恢复 */
    PF_STATE_ENDED          /**< 已结束 */
} pf_state_t;

/* ========================================================================
 *  错误码枚举
 * ======================================================================== */

/**
 * @brief 框架错误码
 *
 * 所有API函数返回此枚举值，PF_OK 表示成功。
 */
typedef enum pf_err {
    PF_OK = 0,                  /**< 操作成功 */
    PF_ERR_INVALID_PID,         /**< 无效的进程ID */
    PF_ERR_INVALID_PARAM,       /**< 无效的参数 */
    PF_ERR_NO_MEMORY,           /**< 内存不足(进程池/事件池已满) */
    PF_ERR_ALREADY_EXISTS,      /**< 资源已存在 */
    PF_ERR_NOT_FOUND,           /**< 未找到指定资源 */
    PF_ERR_INVALID_STATE,       /**< 进程状态不允许此操作 */
    PF_ERR_POOL_FULL,           /**< 内存池已满 */
    PF_ERR_NOT_INIT,            /**< 框架未初始化 */
    PF_ERR_TIMEOUT,             /**< 操作超时 */
    PF_ERR_INTERNAL             /**< 内部错误 */
} pf_err_t;

/* ========================================================================
 *  进程返回码 (从进程函数返回给调度器)
 * ======================================================================== */

/**
 * @brief 进程函数返回码
 *
 * 进程入口函数通过返回此值告知调度器当前状态。
 */
typedef enum pf_rc {
    PF_RC_YIELDED = 0,      /**< 进程主动让出CPU */
    PF_RC_WAITING,           /**< 进程在等待(延迟/条件/事件) */
    PF_RC_EXITED,            /**< 进程已退出 */
    PF_RC_ENDED              /**< 进程正常结束 */
} pf_rc_t;

/**
 * @brief 进程结果码
 *
 * 进程退出时携带的结果，供父进程查询。
 */
typedef enum pf_result {
    PF_RESULT_OK = 0,        /**< 正常结束 */
    PF_RESULT_ERROR,         /**< 错误退出 */
    PF_RESULT_TIMEOUT,       /**< 超时退出 */
    PF_RESULT_CANCELLED,     /**< 被取消 */
    PF_RESULT_USER = 64      /**< 用户自定义结果码起始值 */
} pf_result_t;

/* ========================================================================
 *  参数类型
 * ======================================================================== */

/**
 * @brief 参数数据类型枚举
 */
typedef enum pf_param_type {
    PF_PARAM_NONE = 0,   /**< 无数据 */
    PF_PARAM_I32,        /**< 32位有符号整数 */
    PF_PARAM_U32,        /**< 32位无符号整数 */
    PF_PARAM_F32,        /**< 32位浮点数 */
    PF_PARAM_PTR,        /**< 通用指针 */
    PF_PARAM_BUF         /**< 缓冲区(指针+长度) */
} pf_param_type_t;

/**
 * @brief 通用参数结构体 - 支持任意数据类型的传递
 *
 * 使用联合体实现类型安全的通用数据传递。
 * 使用方法:
 *   设置: pf_param_set_u32(pid, 0, 100);
 *   读取: uint32_t val; pf_param_get_u32(pid, 0, &val);
 */
typedef struct pf_param {
    pf_param_type_t type;    /**< 参数类型标识 */
    union {
        int32_t     i32;     /**< 32位有符号整数 */
        uint32_t    u32;     /**< 32位无符号整数 */
        float       f32;     /**< 32位浮点数 */
        void       *ptr;     /**< 通用指针 */
        struct {
            void    *data;   /**< 缓冲区数据指针 */
            uint16_t size;   /**< 缓冲区数据大小(字节) */
        } buf;               /**< 缓冲区类型 */
    } value;                 /**< 参数值联合体 */
} pf_param_t;

/* ========================================================================
 *  事件结构体
 * ======================================================================== */

/**
 * @brief 事件结构体 - 进程间通信的基本单元
 *
 * 事件可以通过发布/订阅模式广播，也可以通过 pf_event_send 定向发送。
 * 当 dst_pid == PF_PID_INVALID 时表示该事件未指定目标(发布模式)。
 */
typedef struct pf_event {
    pf_event_id_t  id;           /**< 事件ID */
    pf_pid_t       src_pid;      /**< 发送方进程ID */
    pf_pid_t       dst_pid;      /**< 接收方进程ID (PF_PID_INVALID=广播) */
    void          *data;         /**< 事件数据指针(发送方保证数据生命周期) */
    uint16_t       data_size;    /**< 数据大小(字节) */
    uint32_t       timestamp;    /**< 事件产生时刻(系统滴答数) */
} pf_event_t;

/* ========================================================================
 *  事件订阅结构体
 * ======================================================================== */

/**
 * @brief 事件订阅节点
 *
 * 以链表形式挂载在每个进程上，记录该进程订阅的事件ID。
 * 订阅节点从静态内存池分配。
 */
typedef struct pf_event_sub {
    pf_event_id_t       event_id;       /**< 订阅的事件ID */
    pf_pid_t            subscriber_pid;  /**< 订阅者进程ID */
    struct pf_event_sub *next;           /**< 链表下一个节点 */
} pf_event_sub_t;

/* ========================================================================
 *  进程入口函数类型
 ======================================================================== */

/** 进程控制块前向声明 */
struct pf_process;

/**
 * @brief 进程入口函数类型
 *
 * @param self 指向当前进程的控制块
 * @return pf_rc_t 进程返回码，告知调度器下一步操作
 */
typedef pf_rc_t (*pf_process_func_t)(struct pf_process *self);

/* ========================================================================
 *  进程控制块 (PCB)
 * ======================================================================== */

/**
 * @brief 进程控制块 - 管理每个进程的完整状态
 *
 * 每个进程实例对应一个PCB，通过父子关系形成进程树。
 * 设计目标: 在保持功能完整的同时最小化内存占用。
 *
 * 内存占用: 约 56 字节/进程 (32位平台，4个参数槽位)
 */
typedef struct pf_process {
    /* --- 基本标识 (12字节) --- */
    pf_pid_t           pid;            /**< 进程ID，全局唯一 */
    pf_pid_t           parent_pid;     /**< 父进程ID，PF_PID_ROOT表示根进程 */
    const char        *name;           /**< 进程名称，调试用 */

    /* --- 进程函数 (8字节) --- */
    pf_process_func_t  entry;          /**< 进程入口函数 */
    void              *user_data;      /**< 用户自定义数据指针 */

    /* --- 协程状态 (2字节) --- */
    pf_lc_t            lc;             /**< 局部续延点，Duff's Device核心 */

    /* --- 生命周期状态 (2字节) --- */
    pf_state_t         state;          /**< 当前生命周期状态 */
    pf_result_t        result;         /**< 进程结束时的结果码 */

    /* --- 调度信息 (8字节) --- */
    uint8_t            priority;       /**< 调度优先级 0=最高 */
    uint8_t            reserved1;      /**< 保留对齐 */
    uint32_t           wake_tick;      /**< 唤醒时刻(系统滴答数) */

    /* --- 进程树链表 (6字节) --- */
    pf_pid_t           first_child;    /**< 第一个子进程ID */
    pf_pid_t           next_sibling;   /**< 下一个兄弟进程ID */
    uint8_t            child_count;    /**< 子进程数量 */

    /* --- 事件 (指针) --- */
    pf_event_sub_t    *subscriptions;  /**< 事件订阅链表头 */

    /* --- 参数传递 (嵌入数组) --- */
    uint8_t            param_count;            /**< 已使用的参数数量 */
    pf_param_t         params[PF_CONFIG_MAX_PARAMS]; /**< 参数槽位数组 */

    /* --- 待处理事件 (用于中断安全投递) --- */
    pf_event_t         pending_event;  /**< 待处理事件 */
    volatile uint8_t   has_pending;    /**< 是否有待处理事件标志 */

    /* --- SPAWN 辅助字段 (用于在 yield 后保存子进程ID) --- */
    pf_pid_t           spawn_pid;      /**< PF_SPAWN 宏保存的子进程ID */

} pf_process_t;

/* ========================================================================
 *  调度器配置
 * ======================================================================== */

/**
 * @brief 软件定时器结构体
 */
typedef struct pf_timer {
    uint32_t          period_ticks;    /**< 周期(滴答数)，0=单次 */
    uint32_t          expire_tick;     /**< 过期时刻 */
    pf_pid_t          owner_pid;       /**< 拥有者进程ID */
    pf_event_id_t     event_id;        /**< 到期时发送的事件ID */
    uint8_t           active;          /**< 是否激活 */
    struct pf_timer  *next;            /**< 链表下一个 */
} pf_timer_t;

/* ========================================================================
 *  框架配置结构体
 * ======================================================================== */

/**
 * @brief 框架初始化配置
 *
 * 用户在调用 pf_init() 前填充此结构体。
 * 所有内存由用户静态分配，框架内部不使用 malloc。
 *
 * 使用示例:
 * @code
 *   static uint8_t process_buf[PF_PROCESS_BUF_SIZE(16)];
 *   pf_config_t config = {
 *       .max_processes = 16,
 *       .max_events    = 16,
 *       .tick_rate_hz  = 1000,
 *       .process_buf   = process_buf,
 *       .process_buf_size = sizeof(process_buf),
 *   };
 *   pf_init(&config);
 * @endcode
 */
typedef struct pf_config {
    uint16_t    max_processes;       /**< 最大进程数量 */
    uint16_t    max_events;          /**< 最大同时存在的事件数 */
    uint16_t    max_subscriptions;   /**< 最大事件订阅数 */
    uint16_t    max_timers;          /**< 最大软件定时器数量 */
    uint32_t    tick_rate_hz;        /**< 系统滴答频率(Hz)，通常1000 */

    /** 用户提供的静态缓冲区(用于进程池+事件池+订阅池+定时器池) */
    uint8_t    *process_buf;
    uint32_t    process_buf_size;    /**< 缓冲区大小(字节) */

    /** 空闲回调(所有进程都在等待时调用，可用于低功耗) */
    void      (*on_idle)(void);

    /** 断言失败回调 */
    void      (*on_assert)(const char *file, int line);

} pf_config_t;

/* ========================================================================
 *  框架统计信息
 * ======================================================================== */

/**
 * @brief 框架运行统计信息
 */
typedef struct pf_stats {
    uint32_t    tick_count;          /**< 当前系统滴答数 */
    uint32_t    schedule_count;      /**< 总调度次数 */
    uint16_t    active_processes;    /**< 活跃进程数 */
    uint16_t    max_nesting_depth;   /**< 最大嵌套深度 */
    uint16_t    events_sent;         /**< 已发送事件数(累计) */
    uint16_t    events_dropped;      /**< 因池满丢弃的事件数 */
    uint16_t    peak_process_usage;  /**< 进程池峰值使用数 */
    uint16_t    peak_event_usage;    /**< 事件池峰值使用数 */
} pf_stats_t;

/* ========================================================================
 *  辅助宏
 * ======================================================================== */

/**
 * @brief 计算进程池所需缓冲区大小
 *
 * @param n 最大进程数量
 * @return 所需字节数
 */
#define PF_PROCESS_BUF_SIZE(n) \
    ((n) * sizeof(pf_process_t))

/**
 * @brief 计算框架所需的全部静态缓冲区大小
 *
 * 包含: 进程池 + 事件池 + 订阅池 + 定时器池
 *
 * @param np 最大进程数
 * @param ne 最大事件数
 * @param ns 最大订阅数
 * @param nt 最大定时器数
 * @return 所需总字节数
 */
#define PF_TOTAL_BUF_SIZE(np, ne, ns, nt) ( \
    PF_PROCESS_BUF_SIZE(np) +               \
    (ne) * sizeof(pf_event_t) +             \
    (ns) * sizeof(pf_event_sub_t) +         \
    (nt) * sizeof(pf_timer_t) +             \
    (np) * sizeof(uint16_t) +               \
    (ne) * sizeof(uint16_t) +               \
    (ns) * sizeof(uint16_t) +               \
    (nt) * sizeof(uint16_t)                 \
)

#ifdef __cplusplus
}
#endif

#endif /* PF_TYPES_H */
