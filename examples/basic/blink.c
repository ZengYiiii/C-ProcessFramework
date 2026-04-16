/**
 * @file blink.c
 * @brief LED 闪烁示例 - 最简进程示例
 *
 * 演示最基本的进程定义和使用方式：
 *   - PF_PROCESS 定义进程函数
 *   - PF_BEGIN / PF_END 包裹进程体
 *   - PF_DELAY_MS 实现非阻塞延时
 *   - pf_init / pf_run 初始化和运行框架
 *
 * 硬件需求: 一个LED连接到 GPIO 引脚
 * 预期行为: LED 以 500ms 间隔闪烁
 */

#include "pf.h"
#include <stdio.h>

/* ========================================================================
 *  硬件抽象 (PC模拟版)
 * ======================================================================== */

/** 模拟 LED 状态 */
static int g_led_state = 0;

/** 模拟 LED 开 */
static void led_on(void) {
    g_led_state = 1;
    printf("[LED] ON\n");
}

/** 模拟 LED 关 */
static void led_off(void) {
    g_led_state = 0;
    printf("[LED] OFF\n");
}

/* ========================================================================
 *  进程定义
 * ======================================================================== */

/**
 * @brief LED 闪烁进程
 *
 * 最简单的进程示例：循环中交替开关 LED，
 * 每次状态切换间隔 500ms。
 *
 * 调用说明:
 *   此进程由 main() 中创建并启动，作为根进程运行。
 *   不接收任何参数 (user_data = NULL)。
 */
PF_PROCESS(led_blink)
{
    PF_BEGIN();

    printf("[进程] LED闪烁进程启动\n");

    while (1) {
        /* 点亮 LED */
        led_on();

        /* 非阻塞延时 500ms - 此期间其他进程可运行 */
        PF_DELAY_MS(500);

        /* 熄灭 LED */
        led_off();

        /* 非阻塞延时 500ms */
        PF_DELAY_MS(500);
    }

    PF_END();
}

/* ========================================================================
 *  程序入口
 * ======================================================================== */

/**
 * @brief 主函数 - 框架初始化和启动
 *
 * 执行流程:
 *   1. 配置框架参数 (最大进程数、事件数等)
 *   2. 提供静态内存缓冲区
 *   3. 调用 pf_init 初始化框架
 *   4. 创建并启动根进程
 *   5. 调用 pf_run 进入调度主循环
 */
int main(void)
{
    /* 1. 配置框架参数 */
    pf_config_t config;

    /* 2. 提供静态内存缓冲区 */
    /*    宏 PF_TOTAL_BUF_SIZE(进程数, 事件数, 订阅数, 定时器数) 计算所需大小 */
    static uint8_t pool_buf[PF_TOTAL_BUF_SIZE(4, 4, 8, 2)];

    printf("=== ProcessFramework LED闪烁示例 ===\n");
    printf("框架版本: %s\n", pf_get_version());

    /* 3. 填充配置结构体 */
    config.max_processes     = 4;
    config.max_events        = 4;
    config.max_subscriptions = 8;
    config.max_timers        = 2;
    config.tick_rate_hz      = 1000;    /* 1ms 每滴答 */
    config.process_buf       = pool_buf;
    config.process_buf_size  = sizeof(pool_buf);
    config.on_idle           = NULL;
    config.on_assert         = NULL;

    /* 4. 初始化框架 */
    pf_err_t err = pf_init(&config);
    if (err != PF_OK) {
        printf("框架初始化失败: %d\n", err);
        return -1;
    }

    /* 5. 创建 LED 闪烁进程 */
    pf_pid_t blink_pid = pf_process_create(led_blink, "led_blink",
                                            PF_PID_ROOT, NULL);
    if (blink_pid == PF_PID_INVALID) {
        printf("进程创建失败\n");
        return -1;
    }

    /* 6. 启动进程 */
    pf_process_start(blink_pid);

    /* 7. 启动调度器 (裸机环境) */
    /*    注意: pf_run() 永不返回。
     *    在 PC 上为了演示，我们可以用 pf_tick() 循环 */
    printf("调度器启动...\n");

    /* PC模拟: 运行 10 秒后退出 */
    uint32_t start_tick = pf_get_tick();
    while ((pf_get_tick() - start_tick) < 10000) {
        pf_tick();
    }

    printf("\n示例运行结束\n");
    return 0;
}
