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

#include <stdio.h>
#include <stdbool.h>
#include <math.h>

#include "los_task.h"
#include "ohos_init.h"

#include "smart_security.h"
#include "system_config.h"
#include "su_03t.h"
#include "mpu6050.h"
#include "iot.h"
#include "tcp_client.h" // 尽管我们主要作为服务器，但可能需要一些TCP客户端的功能或定义
#include "image_alarm.h"  // 用于图像识别报警的TCP服务器
#include "wifi_device.h"
#include "wifi_hotspot.h"

#define TASK_STACK_SIZE (1024 * 10)
#define TASK_PRIO 25

// 声明 iot_thread 任务函数
void iot_thread(void *arg);

// 网络和TCP初始化线程
static void network_and_tcp_init_thread(void *arg)
{
    (void)arg;
    printf("=== 启动TCP服务器初始化线程 ===\n");

    // 1. 等待WiFi连接成功
    printf("正在等待WiFi连接...\n");
    WifiLinkedInfo linkedInfo;
    while (GetLinkedInfo(&linkedInfo) != WIFI_SUCCESS) {
        printf("WiFi尚未连接，正在等待...\n");
        LOS_Msleep(2000); // 等待2秒后重试
    }
    printf("WiFi连接成功!\n");

    // 2. 初始化并启动图像报警TCP服务器
    printf("正在初始化图像报警TCP服务器...\n");
    if (image_alarm_start() != 0) {
        printf("[错误] 初始化图像报警服务失败!\n");
    } else {
        printf("=== 成功: 图像报警TCP服务器已在端口 %d 上启动 ===\n", IMAGE_ALARM_PORT);
        printf("准备从主机接收人脸识别指令\n");
    }

    printf("TCP服务器初始化线程完成\n");
}

#define MSG_QUEUE_LENGTH                                16
#define BUFFER_LEN                                      sizeof(double) * 5 // PPM + 人体感应 + 加速度(X, Y, Z)

static unsigned int m_msg_queue;
unsigned int m_su03_msg_queue;

// 移除重复的全局变量声明，因为它们已经在smart_security.c中定义了
// bool alarm_light_state = false;
// bool beep_state = false;  
// bool auto_state = true;

/***************************************************************
 * 函数名称: smart_security_thread
 * 说    明: 智慧安防主线程
 * 参    数: 无
 * 返 回 值: 无
 ***************************************************************/
void smart_security_thread(void *arg)
{
    double *data_ptr = NULL;
    double ppm_range = SMOKE_THRESHOLD;      // 使用系统配置的烟雾阈值
    double accel_threshold = ACCEL_THRESHOLD; // 使用系统配置的加速度阈值

    bool light_last_state = false;
    bool beep_last_state = false;

    // 初始化系统配置
    system_config_init();
    
    beep_dev_init();
    alarm_light_init();
    lcd_dev_init();
    lcd_load_ui();
    su03t_init();
    mpu6050_init(); // 初始化 MPU6050

    while(1)
    {
        LOS_QueueRead(m_msg_queue, (void *)&data_ptr, BUFFER_LEN, LOS_WAIT_FOREVER);

        // 将加速度值（原始数据）转换为 g（MPU6050默认±2g量程，16384 LSB/g）
        double ax_g = data_ptr[2] / 16384.0; // 与C7保持一致的原始数据处理
        double ay_g = data_ptr[3] / 16384.0;
        double az_g = data_ptr[4] / 16384.0;

        // 计算综合加速度幅值 sqrt(ax^2 + ay^2 + az^2)
        double accel_magnitude = sqrt(ax_g * ax_g + ay_g * ay_g + az_g * az_g);

        if ((data_ptr[0] > ppm_range || (bool)data_ptr[1] || accel_magnitude > accel_threshold) && get_auto_state())
        {
            set_alarm_light_state(true);
            set_beep_state(true);

            if (get_beep_state() == beep_last_state && get_alarm_light_state() == light_last_state)
            {
                continue;
            }

            if (data_ptr[0] > ppm_range)
            {
                su03t_send_u8_msg(2, 0); // PPM 超标触发
            }
            else if ((bool)data_ptr[1])
            {
                su03t_send_u8_msg(1, 0); // 人体感应触发
            }
            else if (accel_magnitude > accel_threshold)
            {
                su03t_send_u8_msg(3, 0); // 加速度异常触发
            }

            light_last_state = get_alarm_light_state();
            beep_last_state = get_beep_state();
        }
        else if ((data_ptr[0] < ppm_range && !(bool)data_ptr[1] && accel_magnitude <= accel_threshold) && get_auto_state())
        {
            set_alarm_light_state(false);
            set_beep_state(false);
            light_last_state = get_alarm_light_state();
            beep_last_state = get_beep_state();
        }
        else if (!get_auto_state())
        {
            beep_set_state(get_beep_state());
            alarm_light_set_gpio(get_alarm_light_state());
        }

        lcd_set_ppm(data_ptr[0]);
        lcd_set_body_induction((bool)data_ptr[1]);
        lcd_set_beep_state(get_beep_state());
        lcd_set_alarm_light_state(get_alarm_light_state());
        lcd_set_auto_state(get_auto_state());
        lcd_set_accel(ax_g, ay_g, az_g, accel_magnitude);
        lcd_set_wifi_status(mqtt_is_connected()); // 显示WiFi/MQTT连接状态

        // 更新传感器数据供TCP服务器使用
        update_sensor_data(data_ptr[0], (bool)data_ptr[1], (float)accel_magnitude);

        // 发送IoT数据到云端
        static int iot_send_counter = 0;
        if (++iot_send_counter >= 10) { // 每5秒发送一次IoT数据（500ms * 10）
            e_iot_data iot_data = {0};
            iot_data.smoke = data_ptr[0];
            iot_data.body = (bool)data_ptr[1];
            iot_data.acceleration = accel_magnitude;
            iot_data.beep_state = get_beep_state();
            iot_data.alarm_light_state = get_alarm_light_state();
            iot_data.auto_state = get_auto_state();
            
            if (mqtt_is_connected()) {
                send_msg_to_mqtt(&iot_data);
            }
            
            // 发送状态到TCP服务器
            if (tcp_client_is_running()) {
                tcp_client_send_status((float)data_ptr[0], (bool)data_ptr[1], (float)accel_magnitude,
                                     get_beep_state(), get_alarm_light_state(), get_auto_state());
            }
            
            iot_send_counter = 0;
        }

        printf("============= smart security example ==============\n");
        printf("======== data ========\r\n");
        printf("ppm:%5.2f\r\n", data_ptr[0]);
        printf("body_induction:%d\r\n", (bool)data_ptr[1]);
        printf("accel_x:%.2f g, accel_y:%.2f g, accel_z:%.2f g, magnitude:%.2f g\r\n", 
               ax_g, ay_g, az_g, accel_magnitude);
        printf("======== state ========\r\n");
        printf("beep_state:%d\r\n", get_beep_state());
        printf("alarm_light_state:%d\r\n", get_alarm_light_state());
        printf("auto_state:%d\r\n", get_auto_state());

        printf("\r\n");

        LOS_Msleep(500);
    }
}

/***************************************************************
 * 函数名称: device_read_thraed
 * 说    明: 设备读取线程
 * 参    数: 无
 * 返 回 值: 无
 ***************************************************************/
void device_read_thraed(void *arg)
{
    double read_data[5] = {0}; // PPM + 人体感应 + 加速度(X, Y, Z)
    short mpu6050_data[3] = {0}; // 临时存储 MPU6050 原始数据

    mq2_init();
    body_induction_dev_init();
    mpu6050_init(); // 初始化 MPU6050

    while(1)
    {
        mq2_read_data(&read_data[0]);
        body_induction_get_state((bool *)&read_data[1]);
        mpu6050_read_data(mpu6050_data); // 读取加速度 X, Y, Z
        read_data[2] = (double)mpu6050_data[0]; // 转换为 double
        read_data[3] = (double)mpu6050_data[1];
        read_data[4] = (double)mpu6050_data[2];
        LOS_QueueWrite(m_msg_queue, (void *)&read_data, sizeof(read_data), LOS_WAIT_FOREVER);
        LOS_QueueWrite(m_su03_msg_queue, (void *)&read_data, sizeof(read_data), LOS_WAIT_FOREVER);
        LOS_Msleep(500);
    }
}

/***************************************************************
 * 函数名称: smart_security_example
 * 说    明: 开机自启动调用函数
 * 参    数: 无
 * 返 回 值: 无
 ***************************************************************/
void smart_security_example()
{
    printf("=== 开始执行 smart_security_example 函数 ===\n");
    
    unsigned int thread_id_1;
    unsigned int thread_id_2;
    unsigned int thread_id_3;
    TSK_INIT_PARAM_S task_1 = {0};
    TSK_INIT_PARAM_S task_2 = {0};
    TSK_INIT_PARAM_S task_3 = {0};
    unsigned int ret = LOS_OK;

    printf("正在创建消息队列...\n");
    ret = LOS_QueueCreate("queue", MSG_QUEUE_LENGTH, &m_msg_queue, 0, BUFFER_LEN);
    if (ret != LOS_OK)
    {
        printf("创建主消息队列失败 ret:0x%x\n", ret);
        return;
    }
    printf("主消息队列创建成功\n");

    ret = LOS_QueueCreate("su03_queue", MSG_QUEUE_LENGTH, &m_su03_msg_queue, 0, BUFFER_LEN);
    if (ret != LOS_OK)
    {
        printf("创建SU03消息队列失败 ret:0x%x\n", ret);
        return;
    }
    printf("SU03消息队列创建成功\n");

    printf("正在创建任务 1: smart_security_thread...\n");
    task_1.pfnTaskEntry = (TSK_ENTRY_FUNC)smart_security_thread;
    task_1.uwStackSize = 2048;
    task_1.pcName = "smart security thread";
    task_1.usTaskPrio = 24;
    ret = LOS_TaskCreate(&thread_id_1, &task_1);
    if (ret != LOS_OK)
    {
        printf("创建智慧安防任务失败 ret:0x%x\n", ret);
        return;
    }
    printf("智慧安防线程创建成功\n");

    printf("正在创建任务 2: device_read_thread...\n");
    task_2.pfnTaskEntry = (TSK_ENTRY_FUNC)device_read_thraed;
    task_2.uwStackSize = 2048;
    task_2.pcName = "device read thraed";
    task_2.usTaskPrio = 24;
    ret = LOS_TaskCreate(&thread_id_2, &task_2);
    if (ret != LOS_OK)
    {
        printf("创建设备读取任务失败 ret:0x%x\n", ret);
        return;
    }
    printf("设备读取线程创建成功\n");

    // 创建网络和TCP初始化任务
    printf("正在创建网络和TCP初始化任务...\n");
    task_3.pfnTaskEntry = (TSK_ENTRY_FUNC)network_and_tcp_init_thread;
    task_3.uwStackSize = 4096;
    task_3.pcName = "network_tcp_init";
    task_3.usTaskPrio = 25;
    ret = LOS_TaskCreate(&thread_id_3, &task_3);
    if (ret != LOS_OK)
    {
        printf("创建网络初始化任务失败 ret:0x%x\n", ret);
        return;
    }
    printf("网络和TCP初始化任务创建成功\n");
}

APP_FEATURE_INIT(smart_security_example);