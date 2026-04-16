/**
 * @file test_core.c
 * @brief 核心模块单元测试
 *
 * 测试调度器、事件系统、进程嵌套、内存池等核心功能。
 * 在 Windows 平台上编译运行。
 *
 * 编译: gcc -I../core -I../platform tests/test_core.c core/*.c platform/pf_port_win32.c -o test_core
 */

#include "pf.h"
#include <stdio.h>
#include <stdlib.h>

/* ========================================================================
 *  测试辅助宏
 * ======================================================================== */

static int g_tests_passed = 0;
static int g_tests_failed = 0;

#define TEST_ASSERT(cond, msg)                                           \
    do {                                                                \
        if (cond) {                                                     \
            g_tests_passed++;                                           \
            printf("  [PASS] %s\n", msg);                              \
        } else {                                                        \
            g_tests_failed++;                                           \
            printf("  [FAIL] %s (line %d)\n", msg, __LINE__);          \
        }                                                               \
    } while(0)

/* ========================================================================
 *  测试1: 框架初始化
 * ======================================================================== */

static int test_init(void)
{
    static uint8_t pool_buf[PF_TOTAL_BUF_SIZE(8, 8, 16, 2)];
    pf_config_t config;
    pf_err_t err;

    printf("\n--- 测试1: 框架初始化 ---\n");

    config.max_processes     = 8;
    config.max_events        = 8;
    config.max_subscriptions = 16;
    config.max_timers        = 2;
    config.tick_rate_hz      = 1000;
    config.process_buf       = pool_buf;
    config.process_buf_size  = sizeof(pool_buf);
    config.on_idle           = NULL;
    config.on_assert         = NULL;

    err = pf_init(&config);
    TEST_ASSERT(err == PF_OK, "pf_init 成功");
    TEST_ASSERT(pf_get_version() != NULL, "版本号非空");

    return 0;
}

/* ========================================================================
 *  测试2: 内存池
 * ======================================================================== */

static int test_mem_pool(void)
{
    pf_mem_pool_t pool;
    static uint8_t buffer[100 * 8];     /* 100个块，每块8字节 */
    static uint16_t stack[100];
    void *blocks[5];
    int i;

    printf("\n--- 测试2: 内存池 ---\n");

    pf_err_t err = pf_mem_pool_init(&pool, buffer, 8, 100, stack);
    TEST_ASSERT(err == PF_OK, "内存池初始化成功");
    TEST_ASSERT(pf_mem_pool_free_count(&pool) == 100, "初始空闲100块");

    /* 分配5个块 */
    for (i = 0; i < 5; i++) {
        blocks[i] = pf_mem_pool_alloc(&pool);
        TEST_ASSERT(blocks[i] != NULL, "分配块成功");
    }
    TEST_ASSERT(pf_mem_pool_free_count(&pool) == 95, "剩余95块");

    /* 释放中间块 */
    pf_mem_pool_free(&pool, blocks[2]);
    TEST_ASSERT(pf_mem_pool_free_count(&pool) == 96, "释放后96块");

    /* 重新分配 */
    blocks[2] = pf_mem_pool_alloc(&pool);
    TEST_ASSERT(blocks[2] != NULL, "重新分配成功");
    TEST_ASSERT(pf_mem_pool_free_count(&pool) == 95, "重新分配后95块");

    /* 使用率 */
    TEST_ASSERT(pf_mem_pool_usage(&pool) == 5, "使用率5%");

    return 0;
}

/* ========================================================================
 *  测试3: 进程创建和生命周期
 * ======================================================================== */

static volatile int g_test3_count = 0;

PF_PROCESS(test3_process)
{
    PF_BEGIN();
    g_test3_count = 1;
    PF_YIELD();
    g_test3_count = 2;
    PF_YIELD();
    g_test3_count = 3;
    PF_END();
}

static int test_process_lifecycle(void)
{
    static uint8_t pool_buf[PF_TOTAL_BUF_SIZE(8, 4, 8, 2)];
    pf_config_t config = {
        .max_processes     = 8,
        .max_events        = 4,
        .max_subscriptions = 8,
        .max_timers        = 2,
        .tick_rate_hz      = 1000,
        .process_buf       = pool_buf,
        .process_buf_size  = sizeof(pool_buf),
    };

    printf("\n--- 测试3: 进程生命周期 ---\n");

    pf_init(&config);

    pf_pid_t pid = pf_process_create(test3_process, "test3",
                                       PF_PID_ROOT, NULL);
    TEST_ASSERT(pid != PF_PID_INVALID, "进程创建成功");
    TEST_ASSERT(pf_process_get_state(pid) == PF_STATE_CREATED, "初始状态=CREATED");

    pf_process_start(pid);
    TEST_ASSERT(pf_process_get_state(pid) == PF_STATE_READY, "启动后=READY");

    /* 执行第一轮 */
    pf_tick();
    TEST_ASSERT(g_test3_count == 1, "第一轮执行 count=1");

    /* 执行第二轮 */
    pf_tick();
    TEST_ASSERT(g_test3_count == 2, "第二轮执行 count=2");

    /* 执行第三轮 */
    pf_tick();
    TEST_ASSERT(g_test3_count == 3, "第三轮执行 count=3");
    TEST_ASSERT(pf_process_get_state(pid) == PF_STATE_ENDED, "进程结束=ENDED");

    return 0;
}

/* ========================================================================
 *  测试4: 事件系统
 * ======================================================================== */

#define EVT_TEST_1  PF_EVENT_USER_START
#define EVT_TEST_2  (PF_EVENT_USER_START + 1)

static volatile int g_evt_test_received = 0;
static pf_event_t g_evt_test_last;

PF_PROCESS(evt_receiver)
{
    pf_event_t evt;
    PF_BEGIN();

    pf_event_subscribe(self->pid, EVT_TEST_1);

    PF_WAIT_EVENT(EVT_TEST_1, &evt);
    g_evt_test_received = 1;
    g_evt_test_last = evt;

    PF_END();
}

PF_PROCESS(evt_sender)
{
    uint32_t val = 42;
    PF_BEGIN();
    PF_YIELD();  /* 让 receiver 先运行并进入等待 */
    pf_event_publish(EVT_TEST_1, &val, sizeof(val));
    PF_END();
}

static int test_event_system(void)
{
    static uint8_t pool_buf[PF_TOTAL_BUF_SIZE(8, 8, 16, 2)];
    pf_config_t config = {
        .max_processes     = 8,
        .max_events        = 8,
        .max_subscriptions = 16,
        .max_timers        = 2,
        .tick_rate_hz      = 1000,
        .process_buf       = pool_buf,
        .process_buf_size  = sizeof(pool_buf),
    };

    printf("\n--- 测试4: 事件系统 ---\n");

    pf_init(&config);

    g_evt_test_received = 0;

    pf_pid_t recv_pid = pf_process_create(evt_receiver, "receiver",
                                            PF_PID_ROOT, NULL);
    pf_pid_t send_pid = pf_process_create(evt_sender, "sender",
                                            PF_PID_ROOT, NULL);

    pf_process_start(recv_pid);
    pf_process_start(send_pid);

    /* 运行若干轮让事件传递完成 */
    int round;
    for (round = 0; round < 20; round++) {
        pf_tick();
    }

    TEST_ASSERT(g_evt_test_received == 1, "事件接收成功");

    return 0;
}

/* ========================================================================
 *  测试5: 嵌套进程 (父进程启动子进程并等待)
 * ======================================================================== */

static volatile int g_nest_child_result = 0;
static volatile int g_nest_parent_done = 0;

PF_PROCESS(nested_child)
{
    PF_BEGIN();
    PF_YIELD();  /* 让出一次，模拟耗时操作 */
    g_nest_child_result = 99;
    PF_EXIT(PF_RESULT_OK);
}

PF_PROCESS(nested_parent)
{
    PF_BEGIN();

    PF_SPAWN(nested_child, "child", NULL);

    g_nest_parent_done = 1;

    PF_END();
}

static int test_nesting(void)
{
    static uint8_t pool_buf[PF_TOTAL_BUF_SIZE(8, 4, 8, 2)];
    pf_config_t config = {
        .max_processes     = 8,
        .max_events        = 4,
        .max_subscriptions = 8,
        .max_timers        = 2,
        .tick_rate_hz      = 1000,
        .process_buf       = pool_buf,
        .process_buf_size  = sizeof(pool_buf),
    };

    printf("\n--- 测试5: 嵌套进程 ---\n");

    pf_init(&config);

    g_nest_child_result = 0;
    g_nest_parent_done = 0;

    pf_pid_t pid = pf_process_create(nested_parent, "parent",
                                       PF_PID_ROOT, NULL);
    pf_process_start(pid);

    int round;
    for (round = 0; round < 20; round++) {
        pf_tick();
        if (g_nest_parent_done) break;
    }

    TEST_ASSERT(g_nest_child_result == 99, "子进程执行成功");
    TEST_ASSERT(g_nest_parent_done == 1, "父进程在子进程后继续");

    return 0;
}

/* ========================================================================
 *  测试6: 参数传递
 * ======================================================================== */

static int test_param(void)
{
    static uint8_t pool_buf[PF_TOTAL_BUF_SIZE(8, 4, 8, 2)];
    pf_config_t config = {
        .max_processes     = 8,
        .max_events        = 4,
        .max_subscriptions = 8,
        .max_timers        = 2,
        .tick_rate_hz      = 1000,
        .process_buf       = pool_buf,
        .process_buf_size  = sizeof(pool_buf),
    };

    pf_err_t err;
    int32_t out_i32;
    uint32_t out_u32;
    float out_f32;
    void *out_ptr;

    printf("\n--- 测试6: 参数传递 ---\n");

    pf_init(&config);

    pf_pid_t pid = pf_process_create(test3_process, "param_test",
                                       PF_PID_ROOT, NULL);

    /* 测试各种类型的参数设置和读取 */
    err = pf_param_set_i32(pid, 0, -12345);
    TEST_ASSERT(err == PF_OK, "设置 i32 参数");

    err = pf_param_get_i32(pid, 0, &out_i32);
    TEST_ASSERT(err == PF_OK && out_i32 == -12345, "读取 i32 参数正确");

    err = pf_param_set_u32(pid, 1, 99999);
    TEST_ASSERT(err == PF_OK, "设置 u32 参数");

    err = pf_param_get_u32(pid, 1, &out_u32);
    TEST_ASSERT(err == PF_OK && out_u32 == 99999, "读取 u32 参数正确");

    err = pf_param_set_f32(pid, 2, 3.14f);
    TEST_ASSERT(err == PF_OK, "设置 f32 参数");

    err = pf_param_get_f32(pid, 2, &out_f32);
    TEST_ASSERT(err == PF_OK && out_f32 > 3.13f && out_f32 < 3.15f, "读取 f32 参数正确");

    err = pf_param_set_ptr(pid, 3, (void *)0x12345678);
    TEST_ASSERT(err == PF_OK, "设置 ptr 参数");

    err = pf_param_get_ptr(pid, 3, &out_ptr);
    TEST_ASSERT(err == PF_OK && out_ptr == (void *)0x12345678, "读取 ptr 参数正确");

    return 0;
}

/* ========================================================================
 *  主测试入口
 * ======================================================================== */

int main(void)
{
    printf("========================================\n");
    printf("  ProcessFramework 单元测试\n");
    printf("========================================\n");

    test_init();
    test_mem_pool();
    test_process_lifecycle();
    test_event_system();
    test_nesting();
    test_param();

    printf("\n========================================\n");
    printf("  测试结果: %d 通过, %d 失败\n",
           g_tests_passed, g_tests_failed);
    printf("========================================\n");

    return g_tests_failed > 0 ? 1 : 0;
}
