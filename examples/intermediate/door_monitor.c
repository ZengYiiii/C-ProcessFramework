/**
 * @file door_monitor.c
 * @brief 门状态监控示例 - 替代状态机的嵌套进程
 *
 * 演示如何用进程框架替代传统的状态机模式。
 * 包含三层嵌套结构:
 *   1. 顶层: door_monitor_main (协调器)
 *   2. 中层: sensor_reader, state_detector, alarm_handler (并行子进程)
 *   3. 底层: report_sender (由 alarm_handler 嵌套启动)
 *
 * 事件通信:
 *   - EVT_SENSOR_DATA: 传感器数据事件 (sensor_reader → state_detector)
 *   - EVT_DOOR_STATE:  门状态变化事件 (state_detector → alarm_handler)
 *   - EVT_ALARM:       报警事件 (alarm_handler → report_sender)
 */

#include "pf.h"
#include <stdio.h>
#include <stdlib.h>

/* ========================================================================
 *  事件和类型定义
 * ======================================================================== */

#define EVT_SENSOR_DATA   PF_EVENT_USER_START       /**< 传感器数据事件 */
#define EVT_DOOR_STATE    (PF_EVENT_USER_START + 1)  /**< 门状态变化事件 */
#define EVT_ALARM         (PF_EVENT_USER_START + 2)  /**< 报警事件 */

/** 门状态枚举 */
typedef enum {
    DOOR_CLOSED = 0,    /**< 门关闭 */
    DOOR_OPEN,          /**< 门打开 */
    DOOR_AJAR           /**< 门半开 */
} door_state_t;

/** 传感器数据 */
typedef struct {
    float angle;            /**< 门角度 (度) */
    uint32_t timestamp;     /**< 时间戳 */
} sensor_data_t;

/** 门状态变化数据 */
typedef struct {
    door_state_t old_state;
    door_state_t new_state;
    uint32_t timestamp;
} door_state_data_t;

/* ========================================================================
 *  模拟硬件
 * ======================================================================== */

/** 模拟传感器角度 (缓慢变化) */
static float g_sim_angle = 0.0f;
static int g_sim_direction = 1;  /* 1=打开, -1=关闭 */

static float read_door_sensor(void)
{
    /* 模拟角度变化: 0°=关闭, 90°=全开 */
    g_sim_angle += g_sim_direction * (float)(rand() % 15);

    if (g_sim_angle >= 90.0f) {
        g_sim_angle = 90.0f;
        g_sim_direction = -1;
    } else if (g_sim_angle <= 0.0f) {
        g_sim_angle = 0.0f;
        g_sim_direction = 1;
    }

    return g_sim_angle;
}

static const char* door_state_str(door_state_t s)
{
    switch (s) {
    case DOOR_CLOSED: return "关闭";
    case DOOR_OPEN:   return "打开";
    case DOOR_AJAR:   return "半开";
    default:          return "未知";
    }
}

static door_state_t angle_to_state(float angle)
{
    if (angle < 5.0f)   return DOOR_CLOSED;
    if (angle > 45.0f)  return DOOR_OPEN;
    return DOOR_AJAR;
}

/* ========================================================================
 *  子进程: 传感器数据采集
 * ======================================================================== */

/**
 * @brief 传感器数据采集进程
 *
 * 周期性读取门角度传感器，并通过事件发布数据。
 *
 * @param self 进程控制块，user_data 未使用
 */
PF_PROCESS(sensor_reader)
{
    PF_BEGIN();

    printf("[传感器] 采集进程启动\n");

    while (1) {
        /* 每 200ms 采集一次 */
        PF_DELAY_MS(200);

        /* 读取传感器 */
        sensor_data_t data;
        data.angle = read_door_sensor();
        data.timestamp = pf_get_tick();

        /* 发布传感器数据事件 */
        pf_event_publish(EVT_SENSOR_DATA, &data, sizeof(data));
    }

    PF_END();
}

/* ========================================================================
 *  子进程: 门状态判断
 * ======================================================================== */

/**
 * @brief 门状态判断进程
 *
 * 订阅传感器数据事件，根据角度判断门状态。
 * 状态变化时发布门状态变化事件。
 */
PF_PROCESS(state_detector)
{
    pf_event_t evt;
    door_state_t current_state = DOOR_CLOSED;
    door_state_t new_state;

    PF_BEGIN();

    printf("[状态检测] 进程启动\n");

    /* 订阅传感器数据事件 */
    pf_event_subscribe(self->pid, EVT_SENSOR_DATA);

    while (1) {
        /* 等待传感器数据 */
        PF_WAIT_EVENT(EVT_SENSOR_DATA, &evt);

        /* 判断门状态 */
        sensor_data_t *sdata = (sensor_data_t *)evt.data;
        new_state = angle_to_state(sdata->angle);

        /* 状态变化检测 */
        if (new_state != current_state) {
            door_state_data_t state_data;
            state_data.old_state = current_state;
            state_data.new_state = new_state;
            state_data.timestamp = pf_get_tick();

            printf("[状态检测] 门状态: %s -> %s (角度: %.1f°)\n",
                   door_state_str(current_state),
                   door_state_str(new_state),
                   sdata->angle);

            current_state = new_state;

            /* 发布状态变化事件 */
            pf_event_publish(EVT_DOOR_STATE, &state_data, sizeof(state_data));
        }
    }

    PF_END();
}

/* ========================================================================
 *  子进程: 报警发送器 (最内层嵌套)
 * ======================================================================== */

/**
 * @brief 报警报告发送进程
 *
 * 由 alarm_handler 通过 PF_SPAWN 嵌套启动。
 * 模拟通过网络发送报警信息，完成后自动退出。
 */
PF_PROCESS(report_sender)
{
    int alarm_type = 0;

    PF_BEGIN();

    /* 从参数获取报警类型 */
    pf_param_get_i32(self->pid, 0, &alarm_type);

    printf("[报警发送] 开始发送报警(type=%d)...\n", alarm_type);

    /* 模拟网络发送延迟 */
    PF_DELAY_MS(500);

    printf("[报警发送] 报警发送完成\n");

    PF_EXIT(PF_RESULT_OK);
}

/* ========================================================================
 *  子进程: 报警处理
 * ======================================================================== */

/**
 * @brief 报警处理进程
 *
 * 订阅门状态变化事件，检测异常状态(门在非工作时间打开)并触发报警。
 * 报警时嵌套启动 report_sender 子进程发送报警信息。
 */
PF_PROCESS(alarm_handler)
{
    pf_event_t evt;

    PF_BEGIN();

    printf("[报警处理] 进程启动\n");

    /* 订阅门状态变化事件 */
    pf_event_subscribe(self->pid, EVT_DOOR_STATE);

    while (1) {
        /* 等待门状态变化 */
        PF_WAIT_EVENT(EVT_DOOR_STATE, &evt);

        door_state_data_t *sd = (door_state_data_t *)evt.data;

        /* 检测: 门从关闭变为打开 */
        if (sd->old_state == DOOR_CLOSED && sd->new_state == DOOR_OPEN) {
            printf("[报警处理] 检测到门被打开！启动报警流程\n");

            /* 嵌套启动报警发送子进程并等待完成 */
            pf_param_set_i32(self->pid, 0, 1);
            PF_SPAWN(report_sender, "report", NULL);

            printf("[报警处理] 报警流程完成\n");
        }
    }

    PF_END();
}

/* ========================================================================
 *  主进程: 门监控协调器
 * ======================================================================== */

/**
 * @brief 门监控主进程 - 顶层协调器
 *
 * 创建并启动所有子进程，监控子进程运行状态。
 */
PF_PROCESS(door_monitor_main)
{
    pf_pid_t reader_pid, detector_pid, alarm_pid;

    PF_BEGIN();

    printf("\n=== 门监控系统启动 ===\n\n");

    /* 并行启动三个子进程 */
    PF_SPAWN_PARALLEL(sensor_reader, "sensor", NULL, &reader_pid);
    PF_SPAWN_PARALLEL(state_detector, "detector", NULL, &detector_pid);
    PF_SPAWN_PARALLEL(alarm_handler, "alarm", NULL, &alarm_pid);

    printf("[主进程] 所有子进程已启动\n");

    /* 主循环: 监控子进程健康状态 */
    while (1) {
        PF_DELAY_MS(5000);

        /* 检查子进程是否异常退出 */
        if (pf_process_get_state(reader_pid) == PF_STATE_ENDED) {
            printf("[主进程] 传感器进程异常，重启中...\n");
            PF_SPAWN_PARALLEL(sensor_reader, "sensor", NULL, &reader_pid);
        }
    }

    PF_END();
}

/* ========================================================================
 *  主函数
 * ======================================================================== */

int main(void)
{
    static uint8_t pool_buf[PF_TOTAL_BUF_SIZE(16, 16, 32, 4)];

    pf_config_t config = {
        .max_processes     = 16,
        .max_events        = 16,
        .max_subscriptions = 32,
        .max_timers        = 4,
        .tick_rate_hz      = 1000,
        .process_buf       = pool_buf,
        .process_buf_size  = sizeof(pool_buf),
        .on_idle           = NULL,
        .on_assert         = NULL,
    };

    printf("=== 门状态监控示例 (替代状态机) ===\n");

    pf_init(&config);

    pf_pid_t main_pid = pf_process_create(
        door_monitor_main, "door_monitor", PF_PID_ROOT, NULL);
    pf_process_start(main_pid);

    /* PC模拟: 运行 20 秒 */
    uint32_t start = pf_get_tick();
    while ((pf_get_tick() - start) < 20000) {
        pf_tick();
    }

    printf("\n=== 示例运行结束 ===\n");
    return 0;
}
