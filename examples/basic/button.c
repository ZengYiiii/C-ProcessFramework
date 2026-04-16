/**
 * @file button.c
 * @brief 按键消抖与长按检测示例
 *
 * 演示:
 *   - PF_WAIT_UNTIL 等待条件
 *   - PF_DELAY_MS 非阻塞延时
 *   - 进程间事件通信
 *   - 多个并行进程协作
 *
 * 包含两个并行进程:
 *   1. button_scan: 按键扫描+消抖
 *   2. button_handler: 按键事件处理(短按/长按)
 */

#include "pf.h"
#include <stdio.h>

/* ========================================================================
 *  事件ID定义
 * ======================================================================== */

#define EVT_BUTTON_SHORT_PRESS  PF_EVENT_USER_START    /**< 短按事件 */
#define EVT_BUTTON_LONG_PRESS   (PF_EVENT_USER_START + 1)  /**< 长按事件 */

/* ========================================================================
 *  模拟硬件
 * ======================================================================== */

/** 模拟按键状态 (0=释放, 1=按下) */
static volatile int g_button_state = 0;

/** 模拟读取按键GPIO */
static int read_button_gpio(void) {
    return g_button_state;
}

/* ========================================================================
 *  进程定义
 * ======================================================================== */

/**
 * @brief 按键扫描与消抖进程
 *
 * 每 10ms 扫描一次按键状态，经过消抖后发布按键事件。
 * 消抖逻辑: 连续 5 次采样值相同才确认状态变化。
 *
 * 调用说明:
 *   此进程持续运行，自动进行按键扫描。
 *   检测到有效按键事件后通过事件系统发布。
 */
PF_PROCESS(button_scan)
{
    int stable_count = 0;       /* 连续相同采样计数 */
    int last_stable_state = 0;  /* 上次确认的稳定状态 */
    int current_sample;         /* 当前采样值 */

    PF_BEGIN();

    printf("[按键扫描] 进程启动\n");

    /* 保存消抖计数器到 user_data (因为 yield 后局部变量可能丢失) */
    /* 注意: 这里使用静态变量仅用于演示，实际推荐使用 user_data */

    while (1) {
        /* 10ms 扫描间隔 */
        PF_DELAY_MS(10);

        current_sample = read_button_gpio();

        if (current_sample == last_stable_state) {
            /* 状态未变化，重置计数 */
            stable_count = 0;
        } else {
            stable_count++;
            if (stable_count >= 5) {
                /* 确认状态变化 */
                int old_state = last_stable_state;
                last_stable_state = current_sample;
                stable_count = 0;

                /* 发布按键事件 */
                if (old_state == 0 && current_sample == 1) {
                    printf("[按键扫描] 检测到按下\n");
                    pf_event_publish(EVT_BUTTON_SHORT_PRESS, NULL, 0);
                } else if (old_state == 1 && current_sample == 0) {
                    printf("[按键扫描] 检测到释放\n");
                }
            }
        }
    }

    PF_END();
}

/**
 * @brief 按键事件处理进程
 *
 * 订阅按键按下事件，区分短按和长按。
 * 如果按键持续按下超过 2 秒则判定为长按。
 *
 * 调用说明:
 *   此进程订阅按键事件，接收到事件后进行处理。
 */
PF_PROCESS(button_handler)
{
    pf_event_t evt;

    PF_BEGIN();

    printf("[按键处理] 进程启动\n");

    /* 订阅按键按下事件 */
    pf_event_subscribe(self->pid, EVT_BUTTON_SHORT_PRESS);

    while (1) {
        /* 等待按键按下事件 */
        PF_WAIT_EVENT(EVT_BUTTON_SHORT_PRESS, &evt);

        printf("[按键处理] 按键按下，等待判断短按/长按...\n");

        /* 等待 2 秒，检查是否还在按下 */
        uint32_t press_tick = pf_get_tick();

        /* 这里使用 PF_DELAY_MS 和条件判断组合 */
        PF_DELAY_MS(2000);

        if (read_button_gpio() == 1) {
            /* 仍然按下 -> 长按 */
            printf("[按键处理] *** 长按事件 ***\n");
            pf_event_publish(EVT_BUTTON_LONG_PRESS, NULL, 0);
        } else {
            /* 已释放 -> 短按 */
            printf("[按键处理] 短按事件\n");
        }
    }

    PF_END();
}

/**
 * @brief 按键模拟器进程 (仅用于PC测试)
 *
 * 模拟用户按键操作，在特定时间点改变按键状态。
 */
PF_PROCESS(button_simulator)
{
    PF_BEGIN();

    printf("[模拟器] 进程启动\n");

    /* 模拟短按 */
    PF_DELAY_MS(2000);
    printf("[模拟器] 模拟短按\n");
    g_button_state = 1;
    PF_DELAY_MS(200);
    g_button_state = 0;

    /* 模拟长按 */
    PF_DELAY_MS(2000);
    printf("[模拟器] 模拟长按\n");
    g_button_state = 1;
    PF_DELAY_MS(3000);
    g_button_state = 0;

    printf("[模拟器] 模拟结束\n");

    PF_END();
}

/* ========================================================================
 *  主函数
 * ======================================================================== */

int main(void)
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
        .on_idle           = NULL,
        .on_assert         = NULL,
    };

    printf("=== 按键消抖与长按检测示例 ===\n");

    pf_init(&config);

    /* 创建按键相关进程 */
    pf_pid_t scan_pid = pf_process_create(button_scan, "btn_scan",
                                           PF_PID_ROOT, NULL);
    pf_pid_t handler_pid = pf_process_create(button_handler, "btn_handler",
                                              PF_PID_ROOT, NULL);
    pf_pid_t sim_pid = pf_process_create(button_simulator, "btn_sim",
                                          PF_PID_ROOT, NULL);

    pf_process_start(scan_pid);
    pf_process_start(handler_pid);
    pf_process_start(sim_pid);

    /* PC模拟运行 */
    uint32_t start = pf_get_tick();
    while ((pf_get_tick() - start) < 15000) {
        pf_tick();
    }

    printf("\n示例运行结束\n");
    return 0;
}
