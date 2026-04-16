/**
 * @file pf_lc.h
 * @brief 局部续延 (Local Continuation) 实现
 *
 * 基于 Duff's Device 技术实现协程式进程调度。
 * 核心思想：利用 C 语言的 switch-case 语法和 __LINE__ 宏，
 * 在函数内部创建可恢复的执行点。
 *
 * 工作原理:
 *   1. PF_LC_RESUME 使用 switch 展开，初始 lc=0 时从头执行
 *   2. PF_LC_SET 记录当前行号到 lc，并创建 case 标签
 *   3. 函数返回后，下次调用时 switch 跳转到记录的行号
 *   4. 局部变量在 yield 后丢失（仅 lc 被保留在 PCB 中）
 *
 * @note 每个进程仅需 2 字节 (uint16_t) 存储续延状态
 * @warning 进程函数中的局部变量不会在 yield 后保留，
 *          如需保持状态请使用 self->user_data 或参数槽位
 */

#ifndef PF_LC_H
#define PF_LC_H

#include "pf_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================
 *  抑制 switch fallthrough 警告的编译器属性
 * ======================================================================== */

#if defined(__GNUC__) && __GNUC__ >= 7
    #define PF_LC_FALLTHROUGH  __attribute__((fallthrough))
#else
    #define PF_LC_FALLTHROUGH  /* fallthrough */
#endif

/* ========================================================================
 *  局部续延核心宏
 * ======================================================================== */

/**
 * @brief 初始化续延点
 * @param lc 续延变量
 */
#define PF_LC_INIT(lc)         ((lc) = 0)

/**
 * @brief 设置续延点 (记录恢复位置)
 * @param lc 续延变量
 */
#define PF_LC_SET(lc)          \
    ((lc) = __LINE__);         \
    PF_LC_FALLTHROUGH;         \
    case __LINE__:

/**
 * @brief 开始续延恢复 (switch 开始)
 * @param lc 续延变量
 */
#define PF_LC_RESUME(lc)       switch(lc) { case 0:

/**
 * @brief 结束续延块 (switch 结束)
 * @param lc 续延变量
 */
#define PF_LC_END(lc)          } (lc) = 0

/**
 * @brief 检查续延是否已开始
 * @param lc 续延变量
 */
#define PF_LC_ACTIVE(lc)       ((lc) != 0)

#ifdef __cplusplus
}
#endif

#endif /* PF_LC_H */
