/**
 * @file locator_main.c
 * @brief 定位器主流程示例 - 多子进程嵌套的复杂场景
 *
 * 演示一个真实嵌入式产品的流程框架应用：
 *   - GPS LED 控制 (周期性任务)
 *   - GSM LED 控制 (事件驱动)
 *   - 电子围栏检测 (嵌套子进程: 围栏检测 → 越界报警)
 *   - 超速检测 (条件+延时组合)
 *   - 主进程协调 (并行启动所有子进程)
 *
 * 此示例展示了如何用进程框架替代传统定位器产品中
 * 复杂的 while(1)+switch-case 状态机架构。
 */

#include "pf.h"
#include <stdio.h>
#include <stdlib.h>

/* ========================================================================
 *  事件定义
 * ======================================================================== */

#define EVT_GPS_UPDATE      PF_EVENT_USER_START       /**< GPS数据更新 */
#define EVT_NETWORK_STATUS  (PF_EVENT_USER_START + 1)  /**< 网络状态变化 */
#define EVT_GEOFENCE_ALERT  (PF_EVENT_USER_START + 2)  /**< 围栏报警 */
#define EVT_OVERSPEED       (PF_EVENT_USER_START + 3)  /**< 超速报警 */

/* ========================================================================
 *  模拟数据结构
 * ======================================================================== */

/** GPS 信息 */
typedef struct {
    float   latitude;     /**< 纬度 */
    float   longitude;    /**< 经度 */
    float   speed;        /**< 速度 (km/h) */
    int     valid;        /**< 定位有效标志 */
} gps_info_t;

/** 设备配置 */
typedef struct {
    float   fence_lat;        /**< 围栏中心纬度 */
    float   fence_lon;        /**< 围栏中心经度 */
    float   fence_radius;     /**< 围栏半径 (米) */
    float   overspeed_limit;  /**< 超速阈值 (km/h) */
} device_config_t;

/** 模拟的 GPS 数据和配置 */
static gps_info_t g_gps = {0};
static device_config_t g_config = {
    .fence_lat = 30.0f,
    .fence_lon = 120.0f,
    .fence_radius = 500.0f,
    .overspeed_limit = 80.0f,
};
static int g_network_connected = 0;

/* ========================================================================
 *  子进程: GPS LED 控制
 * ======================================================================== */

/**
 * @brief GPS LED 控制进程
 *
 * GPS 有效时 LED 常亮，无效时 LED 闪烁。
 * 每 1 秒检查一次 GPS 状态。
 */
PF_PROCESS(gps_led_process)
{
    int led_state = 0;

    PF_BEGIN();

    printf("[GPS_LED] 进程启动\n");

    while (1) {
        PF_DELAY_MS(1000);

        if (g_gps.valid) {
            /* GPS 有效: LED 常亮 */
            if (!led_state) {
                printf("[GPS_LED] ON (GPS有效)\n");
                led_state = 1;
            }
        } else {
            /* GPS 无效: LED 闪烁 */
            led_state = !led_state;
            printf("[GPS_LED] %s (GPS无效)\n", led_state ? "ON" : "OFF");
        }
    }

    PF_END();
}

/* ========================================================================
 *  子进程: GSM LED 控制
 * ======================================================================== */

/**
 * @brief GSM LED 控制进程
 *
 * 网络已连接 LED 常亮，PDP激活 LED 慢闪，无网络 LED 快闪。
 */
PF_PROCESS(gsm_led_process)
{
    int led_state = 0;

    PF_BEGIN();

    printf("[GSM_LED] 进程启动\n");

    while (1) {
        if (g_network_connected) {
            /* 已连接: 常亮 */
            if (!led_state) {
                printf("[GSM_LED] ON (网络已连接)\n");
                led_state = 1;
            }
            PF_DELAY_MS(2000);
        } else {
            /* 未连接: 快闪 */
            led_state = !led_state;
            printf("[GSM_LED] %s (未连接)\n", led_state ? "ON" : "OFF");
            PF_DELAY_MS(300);
        }
    }

    PF_END();
}

/* ========================================================================
 *  子进程: GPS 数据模拟器
 * ======================================================================== */

/**
 * @brief GPS 数据模拟进程
 *
 * 模拟 GPS 数据的周期性更新。
 * 角度随时间变化，模拟设备移动。
 */
PF_process(gps_simulator)
{
    static float sim_lat = 30.0f;
    static float sim_lon = 120.0f;

    PF_BEGIN();

    printf("[GPS模拟] 启动\n");

    /* 前3秒GPS无效，之后有效 */
    PF_DELAY_MS(3000);
    g_gps.valid = 1;
    printf("[GPS模拟] GPS定位成功\n");

    while (1) {
        PF_DELAY_MS(500);

        /* 模拟位置缓慢变化 */
        sim_lat += (float)(rand() % 100 - 50) * 0.00001f;
        sim_lon += (float)(rand() % 100 - 50) * 0.00001f;

        g_gps.latitude  = sim_lat;
        g_gps.longitude = sim_lon;
        g_gps.speed     = (float)(rand() % 120);

        /* 发布GPS更新事件 */
        pf_event_publish(EVT_GPS_UPDATE, &g_gps, sizeof(g_gps));
    }

    PF_END();
}

/* ========================================================================
 *  子进程: 围栏越界报警发送 (最内层)
 * ======================================================================== */

/**
 * @brief 围栏报警发送进程 (嵌套子进程)
 *
 * 由 geofence_process 通过 PF_SPAWN 嵌套启动。
 * 模拟通过网络发送围栏报警数据包。
 */
PF_PROCESS(fence_report_sender)
{
    PF_BEGIN();

    printf("[围栏报警] 正在发送越界报警...\n");

    /* 模拟网络发送 */
    PF_DELAY_MS(800);

    printf("[围栏报警] 报警发送成功\n");

    PF_EXIT(PF_RESULT_OK);
}

/* ========================================================================
 *  子进程: 电子围栏检测
 * ======================================================================== */

/**
 * @brief 电子围栏检测进程
 *
 * 订阅 GPS 更新事件，检查是否越界。
 * 越界时嵌套启动报警发送子进程。
 */
PF_PROCESS(geofence_process)
{
    pf_event_t evt;
    float distance;

    PF_BEGIN();

    printf("[电子围栏] 进程启动\n");

    /* 订阅 GPS 更新 */
    pf_event_subscribe(self->pid, EVT_GPS_UPDATE);

    while (1) {
        PF_WAIT_EVENT(EVT_GPS_UPDATE, &evt);

        if (!g_gps.valid) continue;

        /* 简化的距离计算 (实际应使用 Haversine 公式) */
        float dlat = g_gps.latitude - g_config.fence_lat;
        float dlon = g_gps.longitude - g_config.fence_lon;
        distance = dlat * dlat + dlon * dlon;  /* 简化为平方距离 */

        /* 检查是否越界 */
        if (distance > 0.0001f) {  /* 模拟阈值 */
            printf("[电子围栏] 检测到越界! 距离=%.4f\n", distance);

            /* 嵌套启动报警发送子进程 */
            PF_SPAWN(fence_report_sender, "fence_report", NULL);
        }
    }

    PF_END();
}

/* ========================================================================
 *  子进程: 超速检测
 * ======================================================================== */

/**
 * @brief 超速检测进程
 *
 * 订阅 GPS 更新事件，检测超速并持续 5 秒后发送报警。
 * 使用 PF_WAIT_UNTIL 等待超速持续时间。
 */
PF_PROCESS(overspeed_process)
{
    pf_event_t evt;
    int overspeed_active = 0;

    PF_BEGIN();

    printf("[超速检测] 进程启动 (阈值: %.0f km/h)\n", g_config.overspeed_limit);

    pf_event_subscribe(self->pid, EVT_GPS_UPDATE);

    while (1) {
        PF_WAIT_EVENT(EVT_GPS_UPDATE, &evt);

        if (!g_gps.valid) continue;

        if (g_gps.speed > g_config.overspeed_limit) {
            if (!overspeed_active) {
                printf("[超速检测] 超速! 当前: %.1f km/h\n", g_gps.speed);
                overspeed_active = 1;
                pf_event_publish(EVT_OVERSPEED, NULL, 0);
            }
        } else {
            if (overspeed_active) {
                printf("[超速检测] 恢复正常: %.1f km/h\n", g_gps.speed);
                overspeed_active = 0;
            }
        }
    }

    PF_END();
}

/* ========================================================================
 *  主进程: 定位器入口
 * ======================================================================== */

/**
 * @brief 定位器主进程
 *
 * 协调所有子进程的启动和监控。
 */
PF_PROCESS(locator_main)
{
    pf_pid_t gps_led, gsm_led, geo, speed, sim;
    pf_pid_t net_sim_pid;

    PF_BEGIN();

    printf("\n=== 定位器系统启动 ===\n\n");

    /* 等待 500ms 让系统初始化 */
    PF_DELAY_MS(500);

    /* 网络模拟: 2秒后连接 */
    printf("[主进程] 等待网络连接...\n");
    PF_DELAY_MS(2000);
    g_network_connected = 1;
    printf("[主进程] 网络已连接\n");

    /* 并行启动所有子进程 */
    PF_SPAWN_PARALLEL(gps_led_process,   "gps_led",   NULL, &gps_led);
    PF_SPAWN_PARALLEL(gsm_led_process,   "gsm_led",   NULL, &gsm_led);
    PF_SPAWN_PARALLEL(geofence_process,  "geofence",  NULL, &geo);
    PF_SPAWN_PARALLEL(overspeed_process, "overspeed", NULL, &speed);
    PF_SPAWN_PARALLEL(gps_simulator,     "gps_sim",   NULL, &sim);

    printf("[主进程] 所有子进程已启动\n\n");

    /* 主循环: 监控子进程健康 */
    while (1) {
        PF_DELAY_MS(10000);

        printf("[主进程] 系统运行中...\n");

        /* 可在此检查子进程状态并重启异常退出的进程 */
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

    printf("=== 定位器主流程示例 ===\n");

    pf_init(&config);

    pf_pid_t pid = pf_process_create(
        locator_main, "locator", PF_PID_ROOT, NULL);
    pf_process_start(pid);

    /* PC模拟: 运行 30 秒 */
    uint32_t start = pf_get_tick();
    while ((pf_get_tick() - start) < 30000) {
        pf_tick();
    }

    printf("\n=== 示例运行结束 ===\n");
    return 0;
}
