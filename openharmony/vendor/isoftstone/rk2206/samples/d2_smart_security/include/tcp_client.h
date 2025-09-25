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

#ifndef __TCP_CLIENT_H__
#define __TCP_CLIENT_H__

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define BUFF_LEN 256

/**
 * 初始化TCP客户端
 * @return 0-成功, -1-失败
 */
int tcp_client_init(void);

/**
 * 启动TCP客户端线程
 * @return 0-成功, -1-失败
 */
int tcp_client_start(void);

/**
 * 停止TCP客户端
 */
void tcp_client_stop(void);

/**
 * 检查TCP客户端是否运行
 * @return true-运行中, false-已停止
 */
bool tcp_client_is_running(void);

/**
 * 发送消息到服务器
 * @param message 要发送的消息
 * @return 发送的字节数，-1表示失败
 */
int tcp_client_send_message(const char *message);

/**
 * 发送安防状态到服务器
 * @param smoke_ppm 烟雾浓度
 * @param body_detected 人体感应
 * @param accel_magnitude 加速度
 * @param beep_state 蜂鸣器状态
 * @param light_state 警示灯状态
 * @param auto_mode 自动模式
 * @return 0-成功, -1-失败
 */
int tcp_client_send_status(float smoke_ppm, bool body_detected, float accel_magnitude,
                          bool beep_state, bool light_state, bool auto_mode);

/**
 * 处理接收到的图像处理结果
 * @param result_data 图像处理结果数据
 */
void process_image_result(const char *result_data);

#ifdef __cplusplus
}
#endif

#endif /* __TCP_CLIENT_H__ */
