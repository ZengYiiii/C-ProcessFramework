/**
 * @file pf_param.c
 * @brief 进程参数传递实现
 */

#include "pf_param.h"
#include "pf_process.h"

/* ========================================================================
 *  内部辅助函数
 * ======================================================================== */

/**
 * @brief 获取参数槽位指针
 *
 * @param pid  进程ID
 * @param slot 槽位索引
 * @return 参数指针，NULL 表示参数无效
 */
static pf_param_t* get_param_slot(pf_pid_t pid, uint8_t slot)
{
    pf_process_t *proc;

    if (slot >= PF_CONFIG_MAX_PARAMS) {
        return NULL;
    }

    proc = pf_process_get_by_pid(pid);
    if (proc == NULL) {
        return NULL;
    }

    return &proc->params[slot];
}

/* ========================================================================
 *  参数设置实现
 * ======================================================================== */

pf_err_t pf_param_set_i32(pf_pid_t pid, uint8_t slot, int32_t value)
{
    pf_param_t *p = get_param_slot(pid, slot);
    if (p == NULL) return PF_ERR_INVALID_PARAM;

    p->type    = PF_PARAM_I32;
    p->value.i32 = value;
    return PF_OK;
}

pf_err_t pf_param_set_u32(pf_pid_t pid, uint8_t slot, uint32_t value)
{
    pf_param_t *p = get_param_slot(pid, slot);
    if (p == NULL) return PF_ERR_INVALID_PARAM;

    p->type    = PF_PARAM_U32;
    p->value.u32 = value;
    return PF_OK;
}

pf_err_t pf_param_set_f32(pf_pid_t pid, uint8_t slot, float value)
{
    pf_param_t *p = get_param_slot(pid, slot);
    if (p == NULL) return PF_ERR_INVALID_PARAM;

    p->type    = PF_PARAM_F32;
    p->value.f32 = value;
    return PF_OK;
}

pf_err_t pf_param_set_ptr(pf_pid_t pid, uint8_t slot, void *value)
{
    pf_param_t *p = get_param_slot(pid, slot);
    if (p == NULL) return PF_ERR_INVALID_PARAM;

    p->type     = PF_PARAM_PTR;
    p->value.ptr = value;
    return PF_OK;
}

pf_err_t pf_param_set_buf(pf_pid_t pid, uint8_t slot, void *data, uint16_t size)
{
    pf_param_t *p = get_param_slot(pid, slot);
    if (p == NULL) return PF_ERR_INVALID_PARAM;

    p->type         = PF_PARAM_BUF;
    p->value.buf.data = data;
    p->value.buf.size = size;
    return PF_OK;
}

/* ========================================================================
 *  参数读取实现
 * ======================================================================== */

pf_err_t pf_param_get_i32(pf_pid_t pid, uint8_t slot, int32_t *out)
{
    pf_param_t *p = get_param_slot(pid, slot);
    if (p == NULL) return PF_ERR_INVALID_PARAM;
    if (p->type != PF_PARAM_I32) return PF_ERR_INVALID_PARAM;
    if (out == NULL) return PF_ERR_INVALID_PARAM;

    *out = p->value.i32;
    return PF_OK;
}

pf_err_t pf_param_get_u32(pf_pid_t pid, uint8_t slot, uint32_t *out)
{
    pf_param_t *p = get_param_slot(pid, slot);
    if (p == NULL) return PF_ERR_INVALID_PARAM;
    if (p->type != PF_PARAM_U32) return PF_ERR_INVALID_PARAM;
    if (out == NULL) return PF_ERR_INVALID_PARAM;

    *out = p->value.u32;
    return PF_OK;
}

pf_err_t pf_param_get_f32(pf_pid_t pid, uint8_t slot, float *out)
{
    pf_param_t *p = get_param_slot(pid, slot);
    if (p == NULL) return PF_ERR_INVALID_PARAM;
    if (p->type != PF_PARAM_F32) return PF_ERR_INVALID_PARAM;
    if (out == NULL) return PF_ERR_INVALID_PARAM;

    *out = p->value.f32;
    return PF_OK;
}

pf_err_t pf_param_get_ptr(pf_pid_t pid, uint8_t slot, void **out)
{
    pf_param_t *p = get_param_slot(pid, slot);
    if (p == NULL) return PF_ERR_INVALID_PARAM;
    if (p->type != PF_PARAM_PTR) return PF_ERR_INVALID_PARAM;
    if (out == NULL) return PF_ERR_INVALID_PARAM;

    *out = p->value.ptr;
    return PF_OK;
}
