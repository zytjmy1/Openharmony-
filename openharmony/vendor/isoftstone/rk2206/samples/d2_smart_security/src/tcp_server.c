/*
 * Copyright (c) 2024 iSoftStone Education Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "tcp_server.h"
#include "smart_security.h"
#include "system_config.h"
#include "iot.h"
#include "los_task.h"
#include <stdio.h>
#include <string.h>

// 简化的TCP服务器状态
typedef struct {
    bool is_running;
    int client_count;
    unsigned int server_thread_id;
} tcp_server_context_t;

static tcp_server_context_t g_tcp_server = {0};

// 外部接口声明
extern bool get_beep_state(void);
extern bool get_alarm_light_state(void);
extern bool get_auto_state(void);
extern double get_last_smoke_data(void);
extern bool get_last_body_state(void);
extern float get_last_accel_magnitude(void);

/**
 * 简化的TCP服务器线程 - 模拟TCP服务器功能
 */
static void tcp_server_thread(void *arg)
{
    printf("[TCP Server] TCP server thread started\n");
    printf("[TCP Server] 配置信息:\n");
    printf("[TCP Server]   IP地址: %s\n", get_board_ip());
    printf("[TCP Server]   端口: %d\n", get_tcp_port());
    printf("[TCP Server]   蜂鸣器: %s\n", is_beep_enabled() ? "启用" : "禁用");
    printf("[TCP Server]   警示灯: %s\n", is_alarm_light_enabled() ? "启用" : "禁用");
    
    g_tcp_server.is_running = true;
    g_tcp_server.client_count = 1; // 模拟一个客户端连接
    
    static int counter = 0;
    while (g_tcp_server.is_running) {
        // 模拟TCP服务器运行，定期打印状态
        if (++counter >= 60) { // 每30秒打印一次状态 (500ms * 60)
            printf("[TCP Server] Server running, simulated clients: %d\n", g_tcp_server.client_count);
            
            // 模拟广播当前状态
            security_status_t status = {0};
            status.smoke_ppm = (float)get_last_smoke_data();
            status.body_detected = get_last_body_state();
            status.accel_magnitude = get_last_accel_magnitude();
            status.beep_state = get_beep_state();
            status.alarm_light_state = get_alarm_light_state();
            status.auto_mode = get_auto_state();
            
            printf("[TCP Server] Status broadcast: smoke=%.2f, body=%d, accel=%.2f, beep=%d, light=%d, auto=%d\n",
                   status.smoke_ppm, status.body_detected, status.accel_magnitude,
                   status.beep_state, status.alarm_light_state, status.auto_mode);
            
            counter = 0;
        }
        
        LOS_Msleep(500); // 500ms延时
    }
    
    printf("[TCP Server] TCP server thread stopped\n");
}

/**
 * 初始化TCP服务器
 */
int tcp_server_init(void)
{
    printf("[TCP Server] Initializing TCP server (simulation mode)...\n");
    g_tcp_server.is_running = false;
    g_tcp_server.client_count = 0;
    g_tcp_server.server_thread_id = 0;
    return 0;
}

/**
 * 启动TCP服务器线程
 */
int tcp_server_start(void)
{
    if (g_tcp_server.is_running) {
        printf("[TCP Server] Server is already running\n");
        return 0;
    }
    
    // 创建TCP服务器线程
    TSK_INIT_PARAM_S task_param = {0};
    task_param.pfnTaskEntry = (TSK_ENTRY_FUNC)tcp_server_thread;
    task_param.uwStackSize = 2048;
    task_param.pcName = "tcp_server";
    task_param.usTaskPrio = 25;
    
    unsigned int ret = LOS_TaskCreate(&g_tcp_server.server_thread_id, &task_param);
    if (ret != LOS_OK) {
        printf("[TCP Server] Failed to create server thread, ret=0x%x\n", ret);
        return -1;
    }
    
    printf("[TCP Server] TCP server started successfully\n");
    return 0;
}

/**
 * 停止TCP服务器
 */
void tcp_server_stop(void)
{
    if (!g_tcp_server.is_running) {
        return;
    }
    
    printf("[TCP Server] Stopping TCP server...\n");
    g_tcp_server.is_running = false;
    g_tcp_server.client_count = 0;
    
    if (g_tcp_server.server_thread_id != 0) {
        LOS_TaskDelete(g_tcp_server.server_thread_id);
        g_tcp_server.server_thread_id = 0;
    }
    
    printf("[TCP Server] TCP server stopped\n");
}

/**
 * 发送状态数据到所有连接的客户端
 */
int tcp_server_broadcast_status(const security_status_t *status)
{
    if (!g_tcp_server.is_running || status == NULL) {
        return 0;
    }
    
    // 模拟数据广播
    printf("[TCP Server] Broadcasting status to %d clients: smoke=%.2f, body=%d, accel=%.2f, beep=%d, light=%d, auto=%d\n",
           g_tcp_server.client_count, status->smoke_ppm, status->body_detected, status->accel_magnitude,
           status->beep_state, status->alarm_light_state, status->auto_mode);
    
    return g_tcp_server.client_count; // 返回模拟的客户端数量
}

/**
 * 检查TCP服务器是否运行
 */
bool tcp_server_is_running(void)
{
    return g_tcp_server.is_running;
}

/**
 * 获取连接的客户端数量
 */
int tcp_server_get_client_count(void)
{
    return g_tcp_server.client_count;
}

/**
 * 模拟处理TCP命令 - 可供外部调用测试
 */
void tcp_server_simulate_command(int cmd_type, int param1, int param2)
{
    printf("[TCP Server] Simulating command: type=%d, param1=%d, param2=%d\n", cmd_type, param1, param2);
    
    switch (cmd_type) {
        case TCP_CMD_SET_ALARM:
            printf("[TCP Server] Setting alarm: beep=%d, light=%d\n", param1, param2);
            set_beep_state(param1 != 0);
            set_alarm_light_state(param2 != 0);
            break;
        case TCP_CMD_SET_AUTO:
            printf("[TCP Server] Setting auto mode: %d\n", param1);
            set_auto_state(param1 != 0);
            break;
        case TCP_CMD_BEEP_CONTROL:
            printf("[TCP Server] Controlling beep: %d\n", param1);
            set_beep_state(param1 != 0);
            break;
        case TCP_CMD_LIGHT_CONTROL:
            printf("[TCP Server] Controlling light: %d\n", param1);
            set_alarm_light_state(param1 != 0);
            break;
        case TCP_CMD_GET_STATUS:
            printf("[TCP Server] Getting status: smoke=%.2f, body=%d, accel=%.2f\n",
                   get_last_smoke_data(), get_last_body_state(), get_last_accel_magnitude());
            break;
        case TCP_CMD_GET_SENSOR:
            printf("[TCP Server] Getting sensor data: smoke=%.2f, body=%d, accel=%.2f\n",
                   get_last_smoke_data(), get_last_body_state(), get_last_accel_magnitude());
            break;
        case TCP_CMD_HEARTBEAT:
            printf("[TCP Server] Heartbeat received\n");
            break;
        default:
            printf("[TCP Server] Unknown command type: %d\n", cmd_type);
            break;
    }
}
