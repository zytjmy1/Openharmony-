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

#include "udp_server.h"
#include "system_config.h"
#include "smart_security.h"
#include "los_task.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

// Network headers
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>

#define UDP_BUFF_LEN 512

// UDP server context
typedef struct {
    bool is_running;
    int server_fd;
    unsigned int server_thread_id;
} udp_server_context_t;

static udp_server_context_t g_udp_server = {0};

/**
 * @brief UDP server message handler
 */
static void udp_server_msg_handle(int fd)
{
    char recv_buf[UDP_BUFF_LEN] = {0};
    struct sockaddr_in client_addr;
    socklen_t client_addr_len = sizeof(client_addr);

    printf("[udp_server] Ready to receive messages.\n");

    while (g_udp_server.is_running) {
        memset(recv_buf, 0, UDP_BUFF_LEN);
        int count = recvfrom(fd, recv_buf, UDP_BUFF_LEN, 0, (struct sockaddr *)&client_addr, &client_addr_len);

        if (count > 0) {
            printf("[udp_server] Received %d bytes from %s:%d\n", count, inet_ntoa(client_addr.sin_addr), ntohs(client_addr.sin_port));
            printf("[udp_server] Message: %s\n", recv_buf);

            // Process the received command
            tcp_control_alarm(recv_buf);

            // Send a response back to the client
            char *response = "Message received!";
            sendto(fd, response, strlen(response), 0, (struct sockaddr *)&client_addr, client_addr_len);

        } else if (count < 0) {
            printf("[udp_server] recvfrom failed, errno: %d, desc: %s\n", errno, strerror(errno));
            LOS_Msleep(2000);
        }
        LOS_Msleep(100);
    }
}

/**
 * @brief UDP server thread function
 */
static void udp_server_thread(void *arg)
{
    printf("[udp_server] UDP server thread started.\n");
    printf("[udp_server] Listening on port %d\n", OC_SERVER_PORT);

    g_udp_server.is_running = true;

    // Create socket
    g_udp_server.server_fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (g_udp_server.server_fd < 0) {
        printf("[udp_server] create socket failed!\n");
        g_udp_server.is_running = false;
        return;
    }

    // Configure server address
    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(OC_SERVER_PORT);
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);

    // Bind socket
    if (bind(g_udp_server.server_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        printf("[udp_server] bind socket failed, errno: %d, desc: %s\n", errno, strerror(errno));
        close(g_udp_server.server_fd);
        g_udp_server.is_running = false;
        return;
    }

    // Handle UDP messages
    udp_server_msg_handle(g_udp_server.server_fd);

    // Clean up
    close(g_udp_server.server_fd);
    g_udp_server.server_fd = -1;
    g_udp_server.is_running = false;
    printf("[udp_server] UDP server thread stopped.\n");
}

/**
 * @brief Initializes the UDP server.
 */
int udp_server_init(void)
{
    printf("[udp_server] Initializing UDP server...\n");
    g_udp_server.is_running = false;
    g_udp_server.server_fd = -1;
    g_udp_server.server_thread_id = 0;
    return 0;
}

/**
 * @brief Starts the UDP server thread.
 */
int udp_server_start(void)
{
    if (g_udp_server.is_running) {
        printf("[udp_server] Server is already running.\n");
        return 0;
    }

    // Create UDP server thread
    TSK_INIT_PARAM_S task_param = {0};
    task_param.pfnTaskEntry = (TSK_ENTRY_FUNC)udp_server_thread;
    task_param.uwStackSize = 4096;
    task_param.pcName = "udp_server";
    task_param.usTaskPrio = 25;

    UINT32 ret = LOS_TaskCreate(&g_udp_server.server_thread_id, &task_param);
    if (ret != LOS_OK) {
        printf("[udp_server] create udp server thread failed!\n");
        return -1;
    }

    return 0;
}

/**
 * @brief Stops the UDP server.
 */
int udp_server_stop(void)
{
    if (!g_udp_server.is_running) {
        printf("[udp_server] Server is not running.\n");
        return 0;
    }

    g_udp_server.is_running = false;
    if (g_udp_server.server_fd > 0) {
        close(g_udp_server.server_fd);
        g_udp_server.server_fd = -1;
    }

    // It's generally not safe to forcefully delete a task.
    // A better approach is to signal the thread to exit and let it clean up itself.
    // LOS_TaskDelete(g_udp_server.server_thread_id);

    printf("[udp_server] UDP server stopped.\n");
    return 0;
}
