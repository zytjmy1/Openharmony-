/*
 * Copyright (c) 2024// ===== 网络配置 =====
// 可以在这里直接修改开发板的IP地址
// #define BOARD_STATIC_IP "192.168.2.1"      // 开发板静态IP地址 (实际获取的IP)
// #define BOARD_GATEWAY   "192.168.2.1"      // 网关地址
// #define BOARD_NETMASK   "255.255.255.0"    // 子网掩码tStone Education Co., Ltd.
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

#ifndef __SYSTEM_CONFIG_H__
#define __SYSTEM_CONFIG_H__

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

// ===== 网络配置 =====
// 开发板会通过WiFi动态获取IP
#define BOARD_STATIC_IP "192.168.10.13"      // 开发板静态IP地址(实际会动态获取)
#define BOARD_GATEWAY   "192.168.10.1"      // 网关地址  
#define BOARD_NETMASK   "255.255.255.0"    // 子网掩码
#define BOARD_DNS       "8.8.8.8"          // DNS服务器

// TCP服务器配置
#define TCP_SERVER_PORT 8888
#define TCP_SERVER_ENABLED false

// TCP客户端配置 - 连接到主机PC
#define OC_SERVER_IP "192.168.10.13"   // 主机服务器IP地址
#define OC_SERVER_PORT 6666            // 主机服务器端口

// 图像处理报警配置
#define IMAGE_ALARM_ENABLED true        // 启用图像报警功能
#define TCP_IMAGE_MODE true             // 通过TCP客户端接收图像结果

// ===== 安防功能配置 =====
// 蜂鸣器控制 - 设置为false可以完全禁用蜂鸣器
#define BEEP_ENABLED false               // 蜂鸣器总开关 (false=禁用声音)
#define BEEP_VOLUME_LEVEL 1             // 蜂鸣器音量等级 (1-100, 1为最小声)

// 警示灯控制
#define ALARM_LIGHT_ENABLED true        // 警示灯开关
#define ALARM_LIGHT_BLINK_MODE true     // 闪烁模式

// 自动模式配置
#define AUTO_MODE_DEFAULT true          // 默认启用自动模式
#define ALARM_COOLDOWN_TIME 5           // 报警冷却时间(秒)

// 传感器阈值
#define SMOKE_THRESHOLD 800.0           // 烟雾阈值
#define ACCEL_THRESHOLD 1.5             // 加速度阈值

// ===== WiFi配置 =====
#define WIFI_SSID "your_wifi_ssid"          // WiFi名称
#define WIFI_PASSWORD "your_wifi_password"       // WiFi密码

// ===== 调试配置 =====
#define DEBUG_MODE true                 // 调试模式
#define SERIAL_DEBUG true               // 串口调试输出

// 蜂鸣器报警配置
#define ALARM_CONFIG_ENABLE_LIGHT true   // 警示灯开关
#define ALARM_CONFIG_AUTO_MODE true      // 自动模式开关
#define ALARM_CONFIG_BEEP_DURATION 3     // 蜂鸣器持续时间（秒）

// TCP命令类型
#define TCP_COMMAND_GET_STATUS 1
#define TCP_COMMAND_SET_STATUS 2
#define TCP_COMMAND_REBOOT 3
#define TCP_COMMAND_FACTORY_RESET 4
#define TCP_COMMAND_GET_VERSION 5
#define TCP_COMMAND_SET_TIME 6
#define TCP_COMMAND_HEARTBEAT 7

// #define IMAGE_ALARM_PORT 9999          // 图像报警端口（备用）

// 常用开发板IP地址范围（用于自动扫描）
#define IP_SCAN_RANGE_1 "192.168.10.13/24"
#define IP_SCAN_RANGE_2 "192.168.2.1/24"

// 函数声明
void system_config_init(void);
bool is_beep_enabled(void);
bool is_alarm_light_enabled(void);
const char* get_board_ip(void);
int get_tcp_port(void);

#ifdef __cplusplus
}
#endif

#endif /* __SYSTEM_CONFIG_H__ */
