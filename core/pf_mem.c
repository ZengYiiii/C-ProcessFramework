/**
 * @file pf_mem.c
 * @brief 静态内存池管理实现
 *
 * 实现固定大小块的 O(1) 内存池分配器。
 * 使用空闲索引栈管理可用块，避免遍历查找。
 */

#include "pf_mem.h"
#include <string.h>

/* ========================================================================
 *  内存池操作实现
 * ======================================================================== */

/**
 * @brief 初始化内存池
 *
 * 初始化流程:
 *   1. 校验参数有效性
 *   2. 设置缓冲区和块参数
 *   3. 初始化空闲索引栈(按顺序压入所有块索引)
 *   4. 所有块初始为空闲状态
 *
 * @param pool        内存池指针
 * @param buffer      内存缓冲区
 * @param block_size  每个块的大小(字节)，不能为0
 * @param block_count 块的数量，不能为0
 * @param free_stack  空闲索引栈缓冲区
 * @return PF_OK 成功, PF_ERR_INVALID_PARAM 参数无效
 */
pf_err_t pf_mem_pool_init(pf_mem_pool_t *pool,
                           uint8_t *buffer,
                           uint16_t block_size,
                           uint16_t block_count,
                           uint16_t *free_stack)
{
    uint16_t i;

    /* 参数校验 */
    if (pool == NULL || buffer == NULL || free_stack == NULL) {
        return PF_ERR_INVALID_PARAM;
    }
    if (block_size == 0 || block_count == 0) {
        return PF_ERR_INVALID_PARAM;
    }

    pool->buffer      = buffer;
    pool->block_size  = block_size;
    pool->block_count = block_count;
    pool->free_count  = block_count;
    pool->free_stack  = free_stack;
    pool->stack_top   = block_count;  /* 栈顶指向下一个可用位置 */

    /* 初始化空闲索引栈: 按顺序压入所有块索引 */
    for (i = 0; i < block_count; i++) {
        free_stack[i] = i;
    }

    /* 可选: 清零缓冲区(调试时可帮助发现未初始化问题) */
    /* memset(buffer, 0, (uint32_t)block_size * block_count); */

    return PF_OK;
}

/**
 * @brief 从内存池分配一个块
 *
 * 实现原理:
 *   1. 检查栈顶是否有空闲索引
 *   2. 弹出栈顶索引
 *   3. 根据索引计算块地址: buffer + index * block_size
 *   4. 空闲计数减1
 *
 * @param pool 内存池指针
 * @return 分配到的块指针，NULL 表示池已满
 */
void* pf_mem_pool_alloc(pf_mem_pool_t *pool)
{
    uint16_t index;
    uint8_t *block;

    if (pool == NULL || pool->stack_top == 0) {
        return NULL;  /* 池已满或参数无效 */
    }

    /* 弹出栈顶的空闲索引 */
    pool->stack_top--;
    index = pool->free_stack[pool->stack_top];

    /* 计算块地址 */
    block = pool->buffer + (uint32_t)index * pool->block_size;

    /* 更新空闲计数 */
    pool->free_count--;

    return block;
}

/**
 * @brief 释放一个块回内存池
 *
 * 实现原理:
 *   1. 根据块地址计算索引: (block - buffer) / block_size
 *   2. 将索引压入空闲栈
 *   3. 空闲计数加1
 *
 * @param pool  内存池指针
 * @param block 要释放的块指针
 */
void pf_mem_pool_free(pf_mem_pool_t *pool, void *block)
{
    uint32_t offset;
    uint16_t index;

    if (pool == NULL || block == NULL) {
        return;
    }

    /* 计算块索引 */
    offset = (uint8_t *)block - pool->buffer;
    index = (uint16_t)(offset / pool->block_size);

    /* 边界检查: 确保块索引有效 */
    if (index >= pool->block_count) {
        return;
    }

    /* 对齐检查: 确保块地址对齐 */
    if ((offset % pool->block_size) != 0) {
        return;
    }

    /* 将索引压回空闲栈 */
    pool->free_stack[pool->stack_top] = index;
    pool->stack_top++;
    pool->free_count++;
}
