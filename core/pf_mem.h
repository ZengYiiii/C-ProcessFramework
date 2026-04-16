/**
 * @file pf_mem.h
 * @brief 静态内存池管理接口
 *
 * 提供固定大小块的内存池分配器，所有内存在初始化时预分配。
 * 分配和释放操作均为 O(1) 时间复杂度。
 *
 * 特点:
 *   - 无内存碎片（固定大小块）
 *   - O(1) 分配/释放
 *   - 无需 malloc/free
 *   - 线程安全（调用者负责加锁）
 */

#ifndef PF_MEM_H
#define PF_MEM_H

#include "pf_types.h"
#include "pf_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================
 *  内存池结构体
 * ======================================================================== */

/**
 * @brief 内存池结构体 - 固定大小块池
 *
 * 使用空闲索引栈管理空闲块，分配/释放均为 O(1)。
 * 内存布局:
 *   buffer:     [block_0][block_1]...[block_N-1]
 *   free_stack: [free_idx_0][free_idx_1]...[free_idx_N-1]
 */
typedef struct pf_mem_pool {
    uint8_t       *buffer;        /**< 内存块缓冲区(用户提供) */
    uint16_t       block_size;    /**< 每个块的大小(字节) */
    uint16_t       block_count;   /**< 块的总数量 */
    uint16_t       free_count;    /**< 当前空闲块数量 */
    uint16_t      *free_stack;    /**< 空闲块索引栈(用户提供) */
    uint16_t       stack_top;     /**< 栈顶指针 */
} pf_mem_pool_t;

/* ========================================================================
 *  内存池操作函数
 * ======================================================================== */

/**
 * @brief 初始化内存池
 *
 * @param pool        内存池指针
 * @param buffer      内存缓冲区(由用户提供，大小 >= block_size * block_count)
 * @param block_size  每个块的大小(字节)
 * @param block_count 块的数量
 * @param free_stack  空闲索引栈(由用户提供，大小 >= block_count * sizeof(uint16_t))
 * @return PF_OK 成功, PF_ERR_INVALID_PARAM 参数无效
 */
pf_err_t pf_mem_pool_init(pf_mem_pool_t *pool,
                           uint8_t *buffer,
                           uint16_t block_size,
                           uint16_t block_count,
                           uint16_t *free_stack);

/**
 * @brief 从内存池分配一个块
 *
 * @param pool 内存池指针
 * @return 分配到的块指针，NULL 表示池已满
 *
 * @note O(1) 时间复杂度
 */
void* pf_mem_pool_alloc(pf_mem_pool_t *pool);

/**
 * @brief 释放一个块回内存池
 *
 * @param pool  内存池指针
 * @param block 要释放的块指针(必须是由 pf_mem_pool_alloc 返回的)
 *
 * @note O(1) 时间复杂度
 * @warning 传入无效指针将导致未定义行为
 */
void pf_mem_pool_free(pf_mem_pool_t *pool, void *block);

/**
 * @brief 获取当前空闲块数量
 *
 * @param pool 内存池指针
 * @return 空闲块数量
 */
PF_INLINE uint16_t pf_mem_pool_free_count(const pf_mem_pool_t *pool) {
    return pool->free_count;
}

/**
 * @brief 获取内存池使用率(百分比)
 *
 * @param pool 内存池指针
 * @return 使用率 0~100
 */
PF_INLINE uint8_t pf_mem_pool_usage(const pf_mem_pool_t *pool) {
    if (pool->block_count == 0) return 0;
    return (uint8_t)((pool->block_count - pool->free_count) * 100 / pool->block_count);
}

#ifdef __cplusplus
}
#endif

#endif /* PF_MEM_H */
