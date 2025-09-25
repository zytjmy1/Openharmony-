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

#include "system_config.h"
#include <stdio.h>

/***************************************************************
 * 函数名称: is_beep_enabled
 * 说    明: 检查蜂鸣器是否启用
 * 参    数: 无
 * 返 回 值: bool - true=启用, false=禁用
 ***************************************************************/
bool is_beep_enabled(void)
{
    return BEEP_ENABLED;
}

/***************************************************************
 * 函数名称: is_alarm_light_enabled
 * 说    明: 检查警示灯是否启用
 * 参    数: 无
 * 返 回 值: bool - true=启用, false=禁用
 ***************************************************************/
bool is_alarm_light_enabled(void)
{
    return ALARM_LIGHT_ENABLED;
}

/***************************************************************
 * 函数名称: get_board_ip
 * 说    明: 获取开发板IP地址
 * 参    数: 无
 * 返 回 值: const char* - IP地址字符串
 ***************************************************************/
const char* get_board_ip(void)
{
    // IP是动态获取的，此函数不再返回有效静态IP
    return "DYNAMIC_IP";
}

/***************************************************************
 * 函数名称: get_tcp_port
 * 说    明: 获取TCP服务端口
 * 参    数: 无
 * 返 回 值: int - 端口号
 ***************************************************************/
int get_tcp_port(void)
{
    return TCP_SERVER_PORT;
}
