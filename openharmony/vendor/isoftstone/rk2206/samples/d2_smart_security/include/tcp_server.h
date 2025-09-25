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

#ifndef __TCP_SERVER_H__
#define __TCP_SERVER_H__

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

// TCP服务器配置
#define TCP_SERVER_PORT 8888
#define TCP_BUFFER_SIZE 512
#define TCP_MAX_CLIENTS 5

// TCP命令类型
typedef enum {
    TCP_CMD_GET_STATUS = 1,    // 获取安防状态
    TCP_CMD_SET_ALARM = 2,     // 设置警报状态
    TCP_CMD_SET_AUTO = 3,      // 设置自动模式
    TCP_CMD_BEEP_CONTROL = 4,  // 蜂鸣器控制
    TCP_CMD_LIGHT_CONTROL = 5, // 警示灯控制
    TCP_CMD_GET_SENSOR = 6,    // 获取传感器数据
    TCP_CMD_HEARTBEAT = 7      // 心跳包
} tcp_cmd_type_t;

// TCP命令结构
typedef struct {
    uint8_t cmd_type;          // 命令类型
    uint8_t param1;            // 参数1
    uint8_t param2;            // 参数2
    uint8_t reserved;          // 保留字段
    char data[64];             // 数据载荷
} tcp_command_t;

// TCP响应结构
typedef struct {
    uint8_t cmd_type;          // 对应的命令类型
    uint8_t status;            // 执行状态(0-成功, 1-失败)
    uint16_t data_len;         // 数据长度
    char data[64];             // 响应数据
} tcp_response_t;

// 安防状态数据结构
typedef struct {
    float smoke_ppm;           // 烟雾浓度
    bool body_detected;        // 人体感应
    float accel_magnitude;     // 加速度幅值
    bool beep_state;           // 蜂鸣器状态
    bool alarm_light_state;    // 警示灯状态
    bool auto_mode;            // 自动模式
    uint32_t timestamp;        // 时间戳
} security_status_t;

/**
 * 初始化TCP服务器
 * @return 0-成功, -1-失败
 */
int tcp_server_init(void);

/**
 * 启动TCP服务器线程
 * @return 0-成功, -1-失败
 */
int tcp_server_start(void);

/**
 * 停止TCP服务器
 */
void tcp_server_stop(void);

/**
 * 发送状态数据到所有连接的客户端
 * @param status 安防状态数据
 * @return 发送的客户端数量
 */
int tcp_server_broadcast_status(const security_status_t *status);

/**
 * 检查TCP服务器是否运行
 * @return true-运行中, false-已停止
 */
bool tcp_server_is_running(void);

/**
 * 获取连接的客户端数量
 * @return 客户端数量
 */
int tcp_server_get_client_count(void);

/**
 * 模拟处理TCP命令 - 可供外部调用测试
 * @param cmd_type 命令类型
 * @param param1 参数1
 * @param param2 参数2
 */
void tcp_server_simulate_command(int cmd_type, int param1, int param2);

#ifdef __cplusplus
}
#endif

#endif /* __TCP_SERVER_H__ */
