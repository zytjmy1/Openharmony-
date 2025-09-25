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

#include "tcp_client.h"
#include "system_config.h"
#include "image_alarm.h"  // 添加图像报警模块
#include "los_task.h"
#include <stdio.h>
#include <string.h>

// 网络相关头文件
#include "lwip/tcp.h"
#include "lwip/ip_addr.h"
#include "lwip/priv/tcp_priv.h"
#include "lwip/stats.h"
#include "lwip/inet_chksum.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h> // 引入errno头文件

// TCP客户端状态
typedef struct {
    bool is_running;
    bool is_connected;
    int client_fd;
    unsigned int client_thread_id;
    struct sockaddr_in server_addr;
} tcp_client_context_t;

static tcp_client_context_t g_tcp_client = {0};

/**
 * TCP客户端消息处理函数
 */
static void tcp_client_msg_handle(int fd, struct sockaddr* dst)
{
    socklen_t len = sizeof(*dst);
    int connect_attempts = 0;
    
    // 连接到服务器
    while (connect(fd, dst, len) < 0)
    {
        printf("[tcp client] connect server failed, errno=%d, desc=%s. Attempt %d\n", errno, strerror(errno), ++connect_attempts);
        close(fd);
        LOS_Msleep(5000);
        fd = socket(AF_INET, SOCK_STREAM, 0); // AF_INET:IPV4;SOCK_STREAM:TCP
        if (fd < 0) {
            printf("[tcp client] create socket fail!\n");
            return;
        }
        
        // 更新文件描述符
        g_tcp_client.client_fd = fd;
        
        // 如果不在运行状态，退出循环
        if (!g_tcp_client.is_running) {
            close(fd);
            return;
        }
    }
    
    printf("[tcp client] Connected to server successfully!\n");
    g_tcp_client.is_connected = true;
    
    int loop_count = 0;
    // 主循环 - 接收主机发送的图像处理结果
    while (g_tcp_client.is_running)
    {
        char buf[BUFF_LEN];
        memset(buf, 0, BUFF_LEN);
        
        // 主要功能：接收主机发送的图像处理结果
        int count = recv(fd, buf, BUFF_LEN, 0);
        
        if (count == -1) {
            printf("[tcp client] receive data fail!\n");
            g_tcp_client.is_connected = false;
            LOS_Msleep(3000);
            break;
        } else if (count > 0) {
            printf("[tcp client] received processing result: %s\n", buf);
            
            // 解析处理结果并触发相应动作
            process_image_result(buf);
            
            // 发送确认回复
            char response[] = "ACK:Result received";
            send(fd, response, strlen(response), 0);
        }
        
        // 每隔一段时间发送心跳
        if (++loop_count % 100 == 0) {  // 减少心跳频率
            char heartbeat[BUFF_LEN];
            sprintf(heartbeat, "D2 Smart Security heartbeat:%d", loop_count/100);
            int send_count = send(fd, heartbeat, strlen(heartbeat), 0);
            if (send_count <= 0) {
                printf("[tcp client] heartbeat failed, disconnected\n");
                g_tcp_client.is_connected = false;
                break;
            }
            printf("[tcp client] heartbeat sent\n");
        }
        
        LOS_Msleep(100); // 更快的响应速度
    }
    
    g_tcp_client.is_connected = false;
    close(fd);
}

/**
 * TCP客户端线程函数
 */
static void tcp_client_thread(void *arg)
{
    printf("[tcp client] TCP client thread started\n");
    printf("[tcp client] Target server: %s:%d\n", OC_SERVER_IP, OC_SERVER_PORT);
    
    g_tcp_client.is_running = true;
    
    while (g_tcp_client.is_running)
    {
        // 创建socket
        g_tcp_client.client_fd = socket(AF_INET, SOCK_STREAM, 0); // AF_INET:IPV4;SOCK_STREAM:TCP
        if (g_tcp_client.client_fd < 0)
        {
            printf("[tcp client] create socket fail!\n");
            LOS_Msleep(5000);
            continue;
        }

        // 设置socket选项
        int flag = 1;
        int ret = setsockopt(g_tcp_client.client_fd, SOL_SOCKET, SO_REUSEADDR, &flag, sizeof(int));
        if (ret != 0) {
            printf("[tcp client] setsockopt fail, ret[%d]!\n", ret);
        }
        
        // 配置服务器地址
        memset(&g_tcp_client.server_addr, 0, sizeof(g_tcp_client.server_addr));
        g_tcp_client.server_addr.sin_family = AF_INET;
        g_tcp_client.server_addr.sin_addr.s_addr = inet_addr(OC_SERVER_IP);
        g_tcp_client.server_addr.sin_port = htons(OC_SERVER_PORT);
        
        printf("[tcp client] connect:%d<%s:%d>\n", g_tcp_client.client_fd, 
               inet_ntoa(g_tcp_client.server_addr.sin_addr), 
               ntohs(g_tcp_client.server_addr.sin_port));
        
        // 处理TCP客户端通信
        tcp_client_msg_handle(g_tcp_client.client_fd, (struct sockaddr*)&g_tcp_client.server_addr);
        
        LOS_Msleep(1000);
    }
    
    printf("[tcp client] TCP client thread stopped\n");
}

/**
 * 初始化TCP客户端
 */
int tcp_client_init(void)
{
    printf("[tcp client] Initializing TCP client...\n");
    g_tcp_client.is_running = false;
    g_tcp_client.is_connected = false;
    g_tcp_client.client_fd = -1;
    g_tcp_client.client_thread_id = 0;
    memset(&g_tcp_client.server_addr, 0, sizeof(g_tcp_client.server_addr));
    return 0;
}

/**
 * 启动TCP客户端线程
 */
int tcp_client_start(void)
{
    if (g_tcp_client.is_running) {
        printf("[tcp client] Client is already running\n");
        return 0;
    }
    
    // 创建TCP客户端线程
    TSK_INIT_PARAM_S task_param = {0};
    task_param.pfnTaskEntry = (TSK_ENTRY_FUNC)tcp_client_thread;
    task_param.uwStackSize = 4096;
    task_param.pcName = "tcp_client";
    task_param.usTaskPrio = 25;
    
    unsigned int ret = LOS_TaskCreate(&g_tcp_client.client_thread_id, &task_param);
    if (ret != LOS_OK) {
        printf("[tcp client] Failed to create client thread, ret=0x%x\n", ret);
        return -1;
    }
    
    printf("[tcp client] TCP client started successfully\n");
    return 0;
}

/**
 * 停止TCP客户端
 */
void tcp_client_stop(void)
{
    if (!g_tcp_client.is_running) {
        return;
    }
    
    printf("[tcp client] Stopping TCP client...\n");
    g_tcp_client.is_running = false;
    g_tcp_client.is_connected = false;
    
    if (g_tcp_client.client_fd >= 0) {
        close(g_tcp_client.client_fd);
        g_tcp_client.client_fd = -1;
    }
    
    if (g_tcp_client.client_thread_id != 0) {
        LOS_TaskDelete(g_tcp_client.client_thread_id);
        g_tcp_client.client_thread_id = 0;
    }
    
    printf("[tcp client] TCP client stopped\n");
}

/**
 * 检查TCP客户端是否运行
 */
bool tcp_client_is_running(void)
{
    return g_tcp_client.is_running && g_tcp_client.is_connected;
}

/**
 * 发送消息到服务器
 */
int tcp_client_send_message(const char *message)
{
    if (!g_tcp_client.is_connected || g_tcp_client.client_fd < 0 || message == NULL) {
        return -1;
    }
    
    int count = send(g_tcp_client.client_fd, message, strlen(message), 0);
    if (count <= 0) {
        printf("[tcp client] send message failed\n");
        g_tcp_client.is_connected = false;
        return -1;
    }
    
    printf("[tcp client] sent message: %s\n", message);
    return count;
}

/**
 * 发送安防状态到服务器
 */
int tcp_client_send_status(float smoke_ppm, bool body_detected, float accel_magnitude,
                          bool beep_state, bool light_state, bool auto_mode)
{
    if (!g_tcp_client.is_connected) {
        return -1;
    }
    
    char status_msg[BUFF_LEN];
    snprintf(status_msg, sizeof(status_msg),
             "STATUS:smoke=%.2f,body=%d,accel=%.2f,beep=%d,light=%d,auto=%d",
             smoke_ppm, body_detected, accel_magnitude, beep_state, light_state, auto_mode);
    
    return tcp_client_send_message(status_msg);
}

/**
 * 处理接收到的图像处理结果
 */
void process_image_result(const char *result_data)
{
    if (result_data == NULL) {
        printf("[tcp client] Invalid result data\n");
        return;
    }
    
    printf("[tcp client] Processing image result: %s\n", result_data);
    
    // 解析结果数据格式：TYPE:CONFIDENCE:DESCRIPTION
    // 例如：FIRE:95:Fire detected in room 1
    char type[32] = {0};
    int confidence = 0;
    char description[200] = {0};
    
    // 简单解析
    int parsed = sscanf(result_data, "%31[^:]:%d:%199[^\n]", type, &confidence, description);
    
    if (parsed >= 2) {
        printf("[tcp client] Parsed - Type: %s, Confidence: %d%%", type, confidence);
        if (parsed >= 3) {
            printf(", Description: %s", description);
        }
        printf("\n");
        
        // 根据检测类型和置信度触发相应动作
        if (confidence >= 60) {  // 置信度阈值
            if (strcmp(type, "FIRE") == 0 || strcmp(type, "SMOKE") == 0) {
                printf("[tcp client] 🔥 HIGH PRIORITY ALERT: %s detected!\n", type);
                // 触发高优先级报警 - 火灾/烟雾
                image_alarm_cmd_t cmd = {0};
                cmd.alarm_type = (strcmp(type, "FIRE") == 0) ? IMAGE_ALARM_FIRE_DETECTED : IMAGE_ALARM_SMOKE_DETECTED;
                cmd.confidence = confidence;
                cmd.priority = 3; // 高优先级
                strncpy(cmd.description, description, sizeof(cmd.description) - 1);
                image_alarm_process_command(&cmd);
            } else if (strcmp(type, "INTRUSION") == 0 || strcmp(type, "UNKNOWN") == 0) {
                printf("[tcp client] ⚠️  MEDIUM PRIORITY ALERT: %s detected!\n", type);
                // 触发中优先级报警 - 入侵/未知人员
                image_alarm_cmd_t cmd = {0};
                cmd.alarm_type = (strcmp(type, "INTRUSION") == 0) ? IMAGE_ALARM_INTRUSION_DETECTED : IMAGE_ALARM_UNKNOWN_PERSON;
                cmd.confidence = confidence;
                cmd.priority = 2; // 中优先级
                strncpy(cmd.description, description, sizeof(cmd.description) - 1);
                image_alarm_process_command(&cmd);
            } else if (strcmp(type, "PERSON") == 0) {
                printf("[tcp client] 👤 LOW PRIORITY INFO: Person detected\n");
                // 触发低优先级报警 - 普通人员
                image_alarm_cmd_t cmd = {0};
                cmd.alarm_type = IMAGE_ALARM_PERSON_DETECTED;
                cmd.confidence = confidence;
                cmd.priority = 1; // 低优先级
                strncpy(cmd.description, description, sizeof(cmd.description) - 1);
                image_alarm_process_command(&cmd);
            } else if (strcmp(type, "CLEAR") == 0) {
                printf("[tcp client] ✅ All clear - Normal state\n");
                // 清除所有报警
                image_alarm_clear_status();
            }
        } else {
            printf("[tcp client] Low confidence detection (%d%%), ignoring\n", confidence);
        }
    } else {
        printf("[tcp client] Failed to parse result data: %s\n", result_data);
    }
}
