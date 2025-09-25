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
#include <unistd.h>
#include <string.h>

#include "los_task.h"
#include "ohos_init.h"
#include "cmsis_os.h"
#include "config_network.h"
#include "lwip/sockets.h"
#include "cJSON.h"

#include "smart_security.h"
#include "su_03t.h"
#include "iot.h"

#define ROUTE_SSID "沐梵民宿"       //wifi账号
#define ROUTE_PASSWORD "MF123456" //wifi密码

#define MSG_QUEUE_LENGTH                                16
#define BUFFER_LEN                                      50

static unsigned int m_msg_queue;
unsigned int m_su03_msg_queue;

bool alarm_light_state = false;
bool beep_state = false;
bool auto_state = false;
bool alarm_beep_state = false;

#define UDP_SERVER_PORT 8888
#define UDP_BUFFER_SIZE 1500

int UdpServerTask(void *arg)
{
    (void)arg;
    // 等待网络连接成功
    while (!IsWifiConnected()) {
        LOS_Msleep(1000);
    }
    int sockfd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_addr_len = sizeof(client_addr);
    char buffer[UDP_BUFFER_SIZE];

    // Wait for the network to be connected.
    while (!IsWifiConnected()) {
        LOS_Msleep(1000);
    }
    printf("Network connected, starting UDP server...\n");

    sockfd = socket(AF_INET, SOCK_DGRAM, 0);
    if (sockfd < 0) {
        printf("Failed to create socket\n");
        return -1;
    }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(UDP_SERVER_PORT);

    if (bind(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        printf("Failed to bind socket\n");
        close(sockfd);
        return -1;
    }

    printf("UDP server listening on port %d\n", UDP_SERVER_PORT);

    while (1) {
        ssize_t recv_len = recvfrom(sockfd, buffer, UDP_BUFFER_SIZE - 1, 0, (struct sockaddr *)&client_addr, &client_addr_len);
        if (recv_len > 0) {
            buffer[recv_len] = '\0';
            printf("Received UDP data: %s\n", buffer);

            cJSON *root = cJSON_Parse(buffer);
            if (root) {
                cJSON *type_item = cJSON_GetObjectItem(root, "type");
                cJSON *data_item = cJSON_GetObjectItem(root, "data");

                if (type_item && cJSON_IsString(type_item) && data_item && cJSON_IsObject(data_item)) {
                    char *type = type_item->valuestring;

                    if (strcmp(type, "alert") == 0) {
                        printf("Alert message received. Triggering alarm.\n");
                        
                        // 立即触发物理报警
                        beep_set_state(true);
                        alarm_light_set_gpio(true);
                        lcd_set_alarm_light_state(true); // 更新UI状态
                        lcd_set_beep_state(true);

                        // 延时一段时间作为报警持续时间
                        LOS_Msleep(3000);

                        // 关闭报警
                        beep_set_state(false);
                        alarm_light_set_gpio(false);
                        lcd_set_alarm_light_state(false);
                        lcd_set_beep_state(false);


                    } else if (strcmp(type, "welcome") == 0) {
                        printf("Welcome message received.\n");
                        alarm_beep_state = false; // 确保主循环中的报警状态为关闭
                        beep_set_state(false);
                        alarm_light_set_gpio(false);

                        cJSON *name_item = cJSON_GetObjectItem(data_item, "name");
                        if (name_item && cJSON_IsString(name_item)) {
                            char *name = name_item->valuestring;
                            char welcome_msg[32];
                            snprintf(welcome_msg, sizeof(welcome_msg), "Welcome, %s", name);
                            printf("%s\n", welcome_msg);
                            
                            // 在屏幕右下角显示欢迎信息
                            lcd_show_string(140, 220, (uint8_t*)welcome_msg, 0x07E0, 0xFFFF, 16, 0); // 绿色字
                            
                            // 欢迎信息显示3秒
                            LOS_Msleep(3000);

                            // 清除欢迎信息 (用背景色覆盖)
                            lcd_show_string(140, 220, (uint8_t*)"                      ", 0xFFFF, 0xFFFF, 16, 0);
                        }
                    }
                }
                cJSON_Delete(root);
            }
        }
    }

    close(sockfd);
    return 0;
}

/***************************************************************
 * 函数名称: alarm_and_beep_control
 * 说    明: 报警和蜂鸣器控制
 * 参    数: ppm - 烟雾浓度
 *           body_induction - 人体感应状态
 * 返 回 值: 无
 ***************************************************************/
void alarm_and_beep_control(double ppm, bool body_induction)
{
    double ppm_range = 800.0;

    if (auto_state)
    {
        if (ppm > ppm_range || body_induction)
        {
            alarm_beep_state = true;
        }
        else
        {
            alarm_beep_state = false;
        }
    }

    if (alarm_beep_state)
    {
        alarm_light_state = true;
        beep_state = true;
        beep_set_state(true);
        alarm_light_set_gpio(true);
    }
    else
    {
        alarm_light_state = false;
        beep_state = false;
        beep_set_state(false);
        alarm_light_set_gpio(false);
    }
}

/***************************************************************
 * 函数名称: iot_thread
 * 说    明: iot线程
 * 参    数: 无
 * 返 回 值: 无
 ***************************************************************/
void iot_thread(void *args) {
  uint8_t mac_address[6] = {0x00, 0xdc, 0xb6, 0x90, 0x00, 0x00};
  // 如果两人同时要连接网络模块（华为云）, 修改这里的mac地址为不一样的

  FlashInit();
  VendorSet(VENDOR_ID_WIFI_MODE, "STA", 3); // 配置为Wifi STA模式
  VendorSet(VENDOR_ID_MAC, mac_address,
            6); // 多人同时做该实验，请修改各自不同的WiFi MAC地址
  VendorSet(VENDOR_ID_WIFI_ROUTE_SSID, ROUTE_SSID, sizeof(ROUTE_SSID));
  VendorSet(VENDOR_ID_WIFI_ROUTE_PASSWD, ROUTE_PASSWORD,
            sizeof(ROUTE_PASSWORD));

reconnect:
  SetWifiModeOff();
  SetWifiModeOn();

  mqtt_init();

  while (1) {
    if (!wait_message()) {
      goto reconnect;
    }
    LOS_Msleep(1000); // 添加短暂延时以避免CPU占用过高
  }
}

/***************************************************************
 * 函数名称: smart_security_thread
 * 说    明: 智慧安防主线程
 * 参    数: 无
 * 返 回 值: 无
 ***************************************************************/
void smart_security_thread(void *arg)
{
    double *data_ptr = NULL;

    e_iot_data iot_data = {0};

    bool light_last_state = false;
    bool beep_last_state = false;

    beep_dev_init();
    alarm_light_init();
    lcd_dev_init();
    lcd_load_ui();
    su03t_init();

    while(1)
    {
        LOS_QueueRead(m_msg_queue, (void *)&data_ptr, BUFFER_LEN, LOS_WAIT_FOREVER);

        alarm_and_beep_control(data_ptr[0], (bool)data_ptr[1]);

        if ((beep_state != beep_last_state) || (alarm_light_state != light_last_state))
        {
            if (data_ptr[0] > 800.0)
            {
                su03t_send_u8_msg(2, 0);
            }
            
            if ((bool)data_ptr[1])
            {
                su03t_send_u8_msg(1, 0);
            }

            light_last_state = alarm_light_state;
            beep_last_state = beep_state;
        }

        lcd_set_ppm(data_ptr[0]);
        lcd_set_body_induction((bool)data_ptr[1]);
        lcd_set_beep_state(beep_state);
        lcd_set_alarm_light_state(alarm_light_state);
        lcd_set_auto_state(auto_state);

        if (mqtt_is_connected()) 
        {
            iot_data.smoke = data_ptr[0];
            iot_data.body = (bool)data_ptr[1];
            iot_data.beep_state = beep_state;
            iot_data.alarm_light_state = alarm_light_state;
            iot_data.auto_state = auto_state;
            send_msg_to_mqtt(&iot_data);
        }

        printf("============= smart security example ==============\n");
        printf("======== data ========\r\n");
        printf("ppm:%5.2f\r\n", data_ptr[0]);
        printf("body_induction:%d\r\n", (bool)data_ptr[1]);
        printf("======== state ========\r\n");
        printf("beep_state:%d\r\n", beep_state);
        printf("alarm_light_state:%d\r\n", alarm_light_state);
        printf("auto_state:%d\r\n", auto_state);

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
    double read_data[2] = {0};

    mq2_init();
    body_induction_dev_init();

    while(1)
    {
        mq2_read_data(&read_data[0]);
        body_induction_get_state((bool *)&read_data[1]);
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
void iot_smart_security_example()
{
    unsigned int thread_id_1;
    unsigned int thread_id_2;
    unsigned int thread_id_3;
    unsigned int thread_id_4;
    TSK_INIT_PARAM_S task_1 = {0};
    TSK_INIT_PARAM_S task_2 = {0};
    TSK_INIT_PARAM_S task_3 = {0};
    TSK_INIT_PARAM_S task_4 = {0};
    unsigned int ret = LOS_OK;

    ret = LOS_QueueCreate("queue", MSG_QUEUE_LENGTH, &m_msg_queue, 0, BUFFER_LEN);
    if (ret != LOS_OK)
    {
        printf("Falied to create Message Queue ret:0x%x\n", ret);
        return;
    }

    ret = LOS_QueueCreate("su03_queue", MSG_QUEUE_LENGTH, &m_su03_msg_queue, 0, BUFFER_LEN);
    if (ret != LOS_OK)
    {
        printf("Falied to create Message Queue ret:0x%x\n", ret);
        return;
    }

    task_1.pfnTaskEntry = (TSK_ENTRY_FUNC)smart_security_thread;
    task_1.uwStackSize = 2048;
    task_1.pcName = "smart security thread";
    task_1.usTaskPrio = 24;
    ret = LOS_TaskCreate(&thread_id_1, &task_1);
    if (ret != LOS_OK)
    {
        printf("Falied to create task ret:0x%x\n", ret);
        return;
    }

    task_2.pfnTaskEntry = (TSK_ENTRY_FUNC)device_read_thraed;
    task_2.uwStackSize = 2048;
    task_2.pcName = "device read thraed";
    task_2.usTaskPrio = 24;
    ret = LOS_TaskCreate(&thread_id_2, &task_2);
    if (ret != LOS_OK)
    {
        printf("Falied to create task ret:0x%x\n", ret);
        return;
    }

    task_3.pfnTaskEntry = (TSK_ENTRY_FUNC)iot_thread;
    task_3.uwStackSize = 20480;
    task_3.pcName = "iot thread";
    task_3.usTaskPrio = 24;
    ret = LOS_TaskCreate(&thread_id_3, &task_3);
    if (ret != LOS_OK)
    {
        printf("Falied to create task ret:0x%x\n", ret);
        return;
    }

    task_4.pfnTaskEntry = (TSK_ENTRY_FUNC)UdpServerTask;
    task_4.uwStackSize = 4096;
    task_4.pcName = "udp server task";
    task_4.usTaskPrio = 25;
    ret = LOS_TaskCreate(&thread_id_4, &task_4);
    if (ret != LOS_OK)
    {
        printf("Falied to create UDP server task ret:0x%x\n", ret);
        return;
    }
}

APP_FEATURE_INIT(iot_smart_security_example);
