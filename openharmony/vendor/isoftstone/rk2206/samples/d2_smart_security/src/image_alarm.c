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

#include "image_alarm.h"
#include "system_config.h"
#include "smart_security.h"
#include "los_task.h"
#include <stdio.h>
#include <string.h>
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

// 网络相关头文件
#include "lwip/tcp.h"
#include "lwip/ip_addr.h"
#include "lwip/priv/tcp_priv.h"
#include "lwip/stats.h"
#include "lwip/inet_chksum.h"

// 图像报警服务状态
typedef struct {
    bool is_running;
    int server_fd;
    unsigned int server_thread_id;
    int udp_server_fd;
    unsigned int udp_server_thread_id;
} image_alarm_context_t;

static image_alarm_context_t g_image_alarm = {0};
static ImageAlarmResult g_latest_alarm_result = {0};
static pthread_mutex_t g_mutex = PTHREAD_MUTEX_INITIALIZER;

// 外部函数声明
extern void tcp_control_alarm(const char* command);

/**
 * 处理TCP客户端连接
 */
static void handle_image_alarm_client(int client_fd, struct sockaddr_in *client_addr)
{
    char buffer[128]; // 缓冲区可以小一些，因为我们只接收简单命令
    
    printf("[图像报警] 客户端已连接: %s:%d\n", 
           inet_ntoa(client_addr->sin_addr), ntohs(client_addr->sin_port));
    
    while (g_image_alarm.is_running) {
        // 接收命令
        int recv_len = recv(client_fd, buffer, sizeof(buffer) - 1, 0);
        if (recv_len <= 0) {
            if (recv_len < 0) {
                printf("[图像报警] 接收错误: %d\n", errno);
            }
            printf("[图像报警] 客户端断开连接或出错\n");
            break;
        }
        
        buffer[recv_len] = '\0';

        // 清理可能存在的换行符
        for (int i = recv_len - 1; i >= 0; i--) {
            if (buffer[i] == '\n' || buffer[i] == '\r') {
                buffer[i] = '\0';
            } else {
                break;
            }
        }

        // 忽略空命令
        if (strlen(buffer) == 0) {
            continue;
        }

        printf("[图像报警] 收到指令: \"%s\"\n", buffer);
        
        // 直接调用在 smart_security.c 中定义的函数来处理指令
        tcp_control_alarm(buffer);
        
        // (可选) 向客户端发送回执
        const char *response = "OK\n";
        send(client_fd, response, strlen(response), 0);
    }
    
    close(client_fd);
    printf("[图像报警] 客户端连接已关闭\n");
}

/**
 * 图像报警服务器线程 (TCP for commands)
 */
static void image_alarm_server_thread(void *arg)
{
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);
    int client_fd;
    
    printf("[Image Alarm TCP] [DEBUG] Server thread started\n");
    
    // 等待网络栈完全初始化
    printf("[Image Alarm TCP] [DEBUG] Waiting for network stack initialization...\n");
    LOS_Msleep(2000);
    
    // 创建socket
    printf("[Image Alarm TCP] [DEBUG] Creating socket...\n");
    g_image_alarm.server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (g_image_alarm.server_fd < 0) {
        printf("[Image Alarm TCP] [ERROR] Failed to create socket! errno might be: %d\n", errno);
        return;
    }
    printf("[Image Alarm TCP] [DEBUG] Socket created successfully (fd: %d)\n", g_image_alarm.server_fd);
    
    // 设置socket选项
    int flag = 1;
    setsockopt(g_image_alarm.server_fd, SOL_SOCKET, SO_REUSEADDR, &flag, sizeof(int));
    
    // 绑定地址
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(IMAGE_ALARM_CMD_PORT);
    
    printf("[Image Alarm TCP] [DEBUG] Binding to port %d...\n", IMAGE_ALARM_CMD_PORT);
    if (bind(g_image_alarm.server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        printf("[Image Alarm TCP] [ERROR] Failed to bind socket to port %d! errno: %d\n", IMAGE_ALARM_CMD_PORT, errno);
        close(g_image_alarm.server_fd);
        return;
    }
    printf("[Image Alarm TCP] [DEBUG] Bind successful.\n");
    
    // 监听连接
    printf("[Image Alarm TCP] [DEBUG] Listening on socket...\n");
    if (listen(g_image_alarm.server_fd, 3) < 0) {
        printf("[Image Alarm TCP] [ERROR] Failed to listen on socket!\n");
        close(g_image_alarm.server_fd);
        return;
    }
    
    printf("[Image Alarm TCP] [SUCCESS] Server is now listening on port %d\n", IMAGE_ALARM_CMD_PORT);
    
    while (g_image_alarm.is_running) {
        // 接受客户端连接
        client_fd = accept(g_image_alarm.server_fd, (struct sockaddr*)&client_addr, &client_len);
        if (client_fd < 0) {
            if (g_image_alarm.is_running) {
                printf("[Image Alarm TCP] [WARNING] Failed to accept client connection.\n");
            }
            continue;
        }
        
        handle_image_alarm_client(client_fd, &client_addr);
    }
    
    close(g_image_alarm.server_fd);
    printf("[Image Alarm TCP] Server thread stopped\n");
}

/**
 * 图像报警结果接收线程 (UDP for results)
 */
static void image_alarm_result_thread(void* arg)
{
    struct sockaddr_in server_addr;

    g_image_alarm.udp_server_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (g_image_alarm.udp_server_fd < 0) {
        perror("[Image Alarm UDP] socket");
        return;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(IMAGE_ALARM_PORT);
    server_addr.sin_addr.s_addr = INADDR_ANY;

    if (bind(g_image_alarm.udp_server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("[Image Alarm UDP] bind");
        close(g_image_alarm.udp_server_fd);
        return;
    }

    printf("[Image Alarm UDP] Server listening on port %d\n", IMAGE_ALARM_PORT);

    while (g_image_alarm.is_running) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        ImageAlarmResult result;
        int n = recvfrom(g_image_alarm.udp_server_fd, &result, sizeof(result), 0, (struct sockaddr*)&client_addr, &client_len);
        if (n > 0) {
            pthread_mutex_lock(&g_mutex);
            g_latest_alarm_result = result;
            pthread_mutex_unlock(&g_mutex);
        }
    }
    close(g_image_alarm.udp_server_fd);
    printf("[Image Alarm UDP] Server thread stopped\n");
}


/**
 * 初始化图像报警模块
 */
int image_alarm_init(void)
{
    printf("[Image Alarm] Initializing image alarm module...\n");
    memset(&g_image_alarm, 0, sizeof(g_image_alarm));
    pthread_mutex_init(&g_mutex, NULL);
    return 0;
}

/**
 * 启动图像报警服务
 */
int image_alarm_start(void)
{
    if (g_image_alarm.is_running) {
        printf("[Image Alarm] Service is already running\n");
        return 0;
    }
    
    g_image_alarm.is_running = true;

    // 创建TCP命令服务器线程
    TSK_INIT_PARAM_S tcp_task_param = {0};
    tcp_task_param.pfnTaskEntry = (TSK_ENTRY_FUNC)image_alarm_server_thread;
    tcp_task_param.uwStackSize = 4096;
    tcp_task_param.pcName = "img_alarm_tcp_server";
    tcp_task_param.usTaskPrio = 25;
    
    unsigned int ret = LOS_TaskCreate(&g_image_alarm.server_thread_id, &tcp_task_param);
    if (ret != LOS_OK) {
        printf("[Image Alarm] Failed to create TCP server thread, ret=0x%x\n", ret);
        g_image_alarm.is_running = false;
        return -1;
    }

    // 创建UDP结果服务器线程
    TSK_INIT_PARAM_S udp_task_param = {0};
    udp_task_param.pfnTaskEntry = (TSK_ENTRY_FUNC)image_alarm_result_thread;
    udp_task_param.uwStackSize = 4096;
    udp_task_param.pcName = "img_alarm_udp_server";
    udp_task_param.usTaskPrio = 25;

    ret = LOS_TaskCreate(&g_image_alarm.udp_server_thread_id, &udp_task_param);
    if (ret != LOS_OK) {
        printf("[Image Alarm] Failed to create UDP server thread, ret=0x%x\n", ret);
        // Stop the TCP thread as well
        g_image_alarm.is_running = false;
        if (g_image_alarm.server_fd > 0) {
            close(g_image_alarm.server_fd);
        }
        LOS_TaskDelete(g_image_alarm.server_thread_id);
        return -1;
    }
    
    printf("[Image Alarm] Service started successfully\n");
    return 0;
}

/**
 * 停止图像报警服务
 */
void image_alarm_stop(void)
{
    if (!g_image_alarm.is_running) {
        return;
    }
    
    printf("[Image Alarm] Stopping service...\n");
    g_image_alarm.is_running = false;
    
    if (g_image_alarm.server_fd > 0) {
        close(g_image_alarm.server_fd);
    }
    if (g_image_alarm.udp_server_fd > 0) {
        close(g_image_alarm.udp_server_fd);
    }
    
    if (g_image_alarm.server_thread_id != 0) {
        LOS_TaskDelete(g_image_alarm.server_thread_id);
        g_image_alarm.server_thread_id = 0;
    }
    if (g_image_alarm.udp_server_thread_id != 0) {
        LOS_TaskDelete(g_image_alarm.udp_server_thread_id);
        g_image_alarm.udp_server_thread_id = 0;
    }
    
    printf("[Image Alarm] Service stopped\n");
}

/**
 * 检查图像报警服务是否运行
 */
bool image_alarm_is_running(void)
{
    return g_image_alarm.is_running;
}

int get_image_alarm_result(ImageAlarmResult *result)
{
    if (result == NULL) {
        return -1;
    }
    pthread_mutex_lock(&g_mutex);
    if (g_latest_alarm_result.type != ALARM_TYPE_NONE) {
        *result = g_latest_alarm_result;
        g_latest_alarm_result.type = ALARM_TYPE_NONE; // 清除，避免重复获取
        pthread_mutex_unlock(&g_mutex);
        return 0;
    }
    pthread_mutex_unlock(&g_mutex);
    return -1;
}

void image_alarm_clear_status(void)
{
    pthread_mutex_lock(&g_mutex);
    g_latest_alarm_result.type = ALARM_TYPE_NONE;
    pthread_mutex_unlock(&g_mutex);
}

AlarmType image_alarm_get_last_alarm(void)
{
    AlarmType type;
    pthread_mutex_lock(&g_mutex);
    type = g_latest_alarm_result.type;
    pthread_mutex_unlock(&g_mutex);
    return type;
}
