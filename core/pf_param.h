/**
 * @file pf_param.h
 * @brief 进程参数传递接口
 *
 * 提供类型安全的参数设置和读取功能。
 * 每个进程有若干个参数槽位(数量由 PF_CONFIG_MAX_PARAMS 配置)，
 * 支持整数、浮点数、指针和缓冲区类型。
 *
 * 使用示例:
 * @code
 *   // 发送方: 向目标进程设置参数
 *   pf_param_set_u32(target_pid, 0, 100);
 *   pf_param_set_ptr(target_pid, 1, my_buffer);
 *
 *   // 接收方: 在进程函数内读取参数
 *   uint32_t count;
 *   pf_param_get_u32(self->pid, 0, &count);
 * @endcode
 */

#ifndef PF_PARAM_H
#define PF_PARAM_H

#include "pf_types.h"
#include "pf_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ========================================================================
 *  参数设置函数
 * ======================================================================== */

/**
 * @brief 设置32位有符号整数参数
 * @param pid   目标进程ID
 * @param slot  参数槽位索引 (0 ~ PF_CONFIG_MAX_PARAMS-1)
 * @param value 参数值
 * @return PF_OK 成功, 其他见 pf_err_t
 */
pf_err_t pf_param_set_i32(pf_pid_t pid, uint8_t slot, int32_t value);

/**
 * @brief 设置32位无符号整数参数
 * @param pid   目标进程ID
 * @param slot  参数槽位索引
 * @param value 参数值
 * @return PF_OK 成功, 其他见 pf_err_t
 */
pf_err_t pf_param_set_u32(pf_pid_t pid, uint8_t slot, uint32_t value);

/**
 * @brief 设置32位浮点数参数
 * @param pid   目标进程ID
 * @param slot  参数槽位索引
 * @param value 参数值
 * @return PF_OK 成功, 其他见 pf_err_t
 */
pf_err_t pf_param_set_f32(pf_pid_t pid, uint8_t slot, float value);

/**
 * @brief 设置通用指针参数
 * @param pid   目标进程ID
 * @param slot  参数槽位索引
 * @param value 参数值
 * @return PF_OK 成功, 其他见 pf_err_t
 */
pf_err_t pf_param_set_ptr(pf_pid_t pid, uint8_t slot, void *value);

/**
 * @brief 设置缓冲区参数
 * @param pid   目标进程ID
 * @param slot  参数槽位索引
 * @param data  缓冲区指针
 * @param size  数据大小(字节)
 * @return PF_OK 成功, 其他见 pf_err_t
 */
pf_err_t pf_param_set_buf(pf_pid_t pid, uint8_t slot, void *data, uint16_t size);

/* ========================================================================
 *  参数读取函数
 * ======================================================================== */

/**
 * @brief 读取32位有符号整数参数
 * @param pid  目标进程ID
 * @param slot 参数槽位索引
 * @param out  输出值指针
 * @return PF_OK 成功, 其他见 pf_err_t
 */
pf_err_t pf_param_get_i32(pf_pid_t pid, uint8_t slot, int32_t *out);

/**
 * @brief 读取32位无符号整数参数
 * @param pid  目标进程ID
 * @param slot 参数槽位索引
 * @param out  输出值指针
 * @return PF_OK 成功, 其他见 pf_err_t
 */
pf_err_t pf_param_get_u32(pf_pid_t pid, uint8_t slot, uint32_t *out);

/**
 * @brief 读取32位浮点数参数
 * @param pid  目标进程ID
 * @param slot 参数槽位索引
 * @param out  输出值指针
 * @return PF_OK 成功, 其他见 pf_err_t
 */
pf_err_t pf_param_get_f32(pf_pid_t pid, uint8_t slot, float *out);

/**
 * @brief 读取通用指针参数
 * @param pid  目标进程ID
 * @param slot 参数槽位索引
 * @param out  输出值指针
 * @return PF_OK 成功, 其他见 pf_err_t
 */
pf_err_t pf_param_get_ptr(pf_pid_t pid, uint8_t slot, void **out);

#ifdef __cplusplus
}
#endif

#endif /* PF_PARAM_H */
