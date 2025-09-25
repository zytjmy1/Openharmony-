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

#ifndef __IMAGE_ALARM_H__
#define __IMAGE_ALARM_H__

#include <stdbool.h>
#include <stdint.h>

#define IMAGE_ALARM_PORT 8888
#define IMAGE_ALARM_CMD_PORT 8889

#ifdef __cplusplus
extern "C" {
#endif

// 图像报警类型
typedef enum {
    IMAGE_ALARM_NONE = 0,           // 无报警
    IMAGE_ALARM_PERSON_DETECTED,    // 检测到人员
    IMAGE_ALARM_FIRE_DETECTED,      // 检测到火灾
    IMAGE_ALARM_SMOKE_DETECTED,     // 检测到烟雾
    IMAGE_ALARM_INTRUSION_DETECTED, // 检测到入侵
    IMAGE_ALARM_OBJECT_DETECTED,    // 检测到异常物体
    IMAGE_ALARM_FACE_RECOGNIZED,    // 人脸识别
    IMAGE_ALARM_UNKNOWN_PERSON      // 未知人员
} image_alarm_type_t;

// AlarmType 枚举
typedef enum {
    ALARM_TYPE_NONE,
    ALARM_TYPE_FIRE,
    ALARM_TYPE_SMOKE,
    ALARM_TYPE_INTRUSION,
    ALARM_TYPE_PERSON,
    ALARM_TYPE_FACE_KNOWN,  // 新增：已知人脸
    ALARM_TYPE_FACE_UNKNOWN, // 新增：未知人脸（等同于入侵）
    ALARM_TYPE_CLEAR
} AlarmType;

/**
 * @brief 图像报警结果结构体
 */
typedef struct {
    AlarmType type;             // 报警类型
    int confidence;             // 置信度
    char description[128];      // 描述信息
    char person_name[32];       // 新增：识别到的人名
} ImageAlarmResult;

// 图像报警命令结构
typedef struct {
    uint8_t cmd_type;              // 命令类型
    uint8_t alarm_type;            // 报警类型 (image_alarm_type_t)
    uint8_t confidence;            // 置信度 (0-100)
    uint8_t priority;              // 优先级 (1-5, 5最高)
    float x, y, w, h;              // 检测区域坐标 (归一化坐标 0.0-1.0)
    char description[64];          // 描述信息
    uint32_t timestamp;            // 时间戳
} image_alarm_cmd_t;

// 图像报警响应结构体
typedef struct {
    uint8_t status;                // 处理状态 (0-成功, 1-失败)
    uint8_t action_taken;          // 已采取的动作
    char message[32];              // 响应消息
} image_alarm_response_t;

/**
 * 初始化图像报警模块
 * @return 0-成功, -1-失败
 */
int image_alarm_init(void);

/**
 * 启动图像报警服务
 * @return 0-成功, -1-失败
 */
int image_alarm_start(void);

/**
 * 停止图像报警服务
 */
void image_alarm_stop(void);

/**
 * 检查图像报警服务是否运行
 * @return true-运行中, false-已停止
 */
bool image_alarm_is_running(void);

/**
 * @brief 获取最新的图像报警结果
 * 
 * @param result 指向 ImageAlarmResult 结构体的指针，用于存储结果
 * @return int 0 表示成功，-1 表示没有新的报警
 */
int get_image_alarm_result(ImageAlarmResult *result);

/**
 * @brief 清除报警状态
 * 
 */
void image_alarm_clear_status(void);

/**
 * @brief 获取最新的报警类型
 * 
 * @return AlarmType 
 */
AlarmType image_alarm_get_last_alarm(void);

#ifdef __cplusplus
}
#endif

#endif /* __IMAGE_ALARM_H__ */
