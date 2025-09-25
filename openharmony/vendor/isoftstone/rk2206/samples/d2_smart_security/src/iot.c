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
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <sys/types.h>

// Define nfds_t if not defined
#ifndef __NFDS_T_DEFINED
#define __NFDS_T_DEFINED
typedef unsigned long nfds_t;
#endif

#include "lwip/inet.h" // For inet_ntoa
#include "MQTTClient.h"
#include "cJSON.h"
#include "cmsis_os2.h"
#include "config_network.h"
#include "system_config.h"
#include "iot.h"
#include "los_task.h"
#include "ohos_init.h"

#define MQTT_DEVICES_PWD "5e2c8786aa50b23cb31e3a0940fd5bf3e4962cc37729975ec128ccffdb9235fd"
#define HOST_ADDR "472142b4b5.st1.iotda-device.cn-east-3.myhuaweicloud.com"
#define DEVICE_ID "68672be17d33413cbacab960_Test_1_0_0_2025070401"
#define USERNAME "68672be17d33413cbacab960_Test_1" // MQTT用户名

#define ROUTE_SSID "沐梵民宿"           // 使用系统配置的WiFi账号
#define ROUTE_PASSWORD "MF123456"   // 使用系统配置的WiFi密码

#define PUBLISH_TOPIC "$oc/devices/" USERNAME "/sys/properties/report"
#define SUBCRIB_TOPIC "$oc/devices/" USERNAME "/sys/commands/#"
#define RESPONSE_TOPIC "$oc/devices/" USERNAME "/sys/commands/response"

#define MAX_BUFFER_LENGTH 512
#define MAX_STRING_LENGTH 64

static unsigned char sendBuf[MAX_BUFFER_LENGTH];
static unsigned char readBuf[MAX_BUFFER_LENGTH];

Network network;
MQTTClient client;

static char mqtt_devid[64] = DEVICE_ID;
static char mqtt_pwd[72] = MQTT_DEVICES_PWD;
static char mqtt_username[64] = USERNAME;
// // static char mqtt_hostaddr[64] = HOST_ADDR;  // 注释掉未使用的变量  // 未使用，注释掉

static char publish_topic[128] = PUBLISH_TOPIC;
static char subcribe_topic[128] = SUBCRIB_TOPIC;
static char response_topic[128] = RESPONSE_TOPIC;

static unsigned int mqttConnectFlag = 0;

// 外部变量声明
extern bool alarm_light_state;
extern bool beep_state;
extern bool auto_state;

// 外部函数声明
extern void set_alarm_light_state(bool state);
extern void set_beep_state(bool state);
extern void set_auto_state(bool state);
extern void lcd_set_wifi_status(bool connected);

int get_wifi_info(WifiLinkedInfo *info)
{
    int ret = -1;
    unsigned int retry = 30; // Increased retry count

    memset(info, 0, sizeof(WifiLinkedInfo));

    while (retry--) {
        if (GetLinkedInfo(info) == WIFI_SUCCESS && info->connState == WIFI_CONNECTED && info->ipAddress != 0) {
            printf("[WIFI] IP: %s\n", inet_ntoa(info->ipAddress));
            ret = 0;
            break;
        }
        LOS_Msleep(1000);
    }
    return ret;
}

/***************************************************************
* 函数名称: send_msg_to_mqtt
* 说    明: 发送信息到iot
* 参    数: e_iot_data *iot_data：数据
* 返 回 值: 无
***************************************************************/
void send_msg_to_mqtt(e_iot_data *iot_data) {
    int rc;
    MQTTMessage message;
    char payload[MAX_BUFFER_LENGTH] = {0};
    char str[MAX_STRING_LENGTH] = {0};

    if (mqttConnectFlag == 0) {
        printf("mqtt not connect\n");
        return;
    }

    cJSON *root = cJSON_CreateObject();
    if (root != NULL) {
        cJSON *serv_arr = cJSON_AddArrayToObject(root, "services");
        cJSON *arr_item = cJSON_CreateObject();
        cJSON_AddStringToObject(arr_item, "service_id", "smart_security");
        cJSON *pro_obj = cJSON_CreateObject();
        cJSON_AddItemToObject(arr_item, "properties", pro_obj);

        memset(str, 0, MAX_STRING_LENGTH);
        // 烟雾浓度
        sprintf(str, "%.2fppm", iot_data->smoke);
        cJSON_AddStringToObject(pro_obj, "smoke", str);

        // 人体感应
        if (iot_data->body == true) {
            cJSON_AddStringToObject(pro_obj, "body_state", "有人");
        } else {
            cJSON_AddStringToObject(pro_obj, "body_state", "无人");
        }

        // 加速度值
        sprintf(str, "%.2fg", iot_data->acceleration);
        cJSON_AddStringToObject(pro_obj, "acceleration", str);

        // 警报灯状态
        if (iot_data->alarm_light_state == true) {
            cJSON_AddStringToObject(pro_obj, "alarm_light_state", "开启");
        } else {
            cJSON_AddStringToObject(pro_obj, "alarm_light_state", "关闭");
        }

        // 蜂鸣器状态
        if (iot_data->beep_state == true) {
            cJSON_AddStringToObject(pro_obj, "beep_state", "开启");
        } else {
            cJSON_AddStringToObject(pro_obj, "beep_state", "关闭");
        }

        // 自动状态模式
        if (iot_data->auto_state == true) {
            cJSON_AddStringToObject(pro_obj, "auto_state", "开启");
        } else {
            cJSON_AddStringToObject(pro_obj, "auto_state", "关闭");
        }

        cJSON_AddItemToArray(serv_arr, arr_item);

        char *payload_str = cJSON_PrintUnformatted(root);
        strcpy(payload, payload_str);

        cJSON_free(payload_str);
        cJSON_Delete(root);
    }

    message.qos = 0;
    message.retained = 0;
    message.payload = payload;
    message.payloadlen = strlen(payload);

    sprintf(publish_topic, "$oc/devices/%s/sys/properties/report", mqtt_devid);
    if ((rc = MQTTPublish(&client, publish_topic, &message)) != 0) {
        printf("Return code from MQTT publish is %d\n", rc);
        mqttConnectFlag = 0;
    } else {
        printf("mqtt publish success:%s\n", payload);
    }
}

/***************************************************************
* 函数名称: mqtt_message_arrived
* 说    明: 接收mqtt数据
* 参    数: MessageData *data
* 返 回 值: 无
***************************************************************/
void mqtt_message_arrived(MessageData *data) {
    int rc;
    cJSON *root = NULL;
    cJSON *cmd_name = NULL;
    char *cmd_name_str = NULL;
    char *request_id_idx = NULL;
    char request_id[20] = {0};
    MQTTMessage message;
    char payload[MAX_BUFFER_LENGTH];
    char rsptopic[128] = {0};

    printf("Message arrived on topic %.*s: %.*s\n",
           data->topicName->lenstring.len, data->topicName->lenstring.data,
           data->message->payloadlen, data->message->payload);

    // get request id
    request_id_idx = strstr(data->topicName->lenstring.data, "request_id=");
    if (request_id_idx != NULL) {
        strncpy(request_id, request_id_idx + 11, 19);
    }

    // create response topic
    sprintf(response_topic, "$oc/devices/%s/sys/commands/response", mqtt_devid);
    sprintf(rsptopic, "%s/request_id=%s", response_topic, request_id);

    // response message
    message.qos = 0;
    message.retained = 0;
    message.payload = payload;
    sprintf(payload, "{ \
        \"result_code\": 0, \
        \"response_name\": \"COMMAND_RESPONSE\", \
        \"paras\": { \
            \"result\": \"success\" \
        } \
        }");
    message.payloadlen = strlen(payload);

    // publish the msg to response topic
    if ((rc = MQTTPublish(&client, rsptopic, &message)) != 0) {
        printf("Return code from MQTT publish is %d\n", rc);
        mqttConnectFlag = 0;
    }

    // 解析命令 - 使用 smart_security.c 中定义的函数
    root = cJSON_ParseWithLength(data->message->payload, data->message->payloadlen);
    if (root != NULL) {
        cmd_name = cJSON_GetObjectItem(root, "command_name");
        if (cmd_name != NULL) {
            cmd_name_str = cJSON_GetStringValue(cmd_name);
            if (!strcmp(cmd_name_str, "alarm_light_control")) {
                // 调用 smart_security.c 中定义的函数
                cJSON *para_obj = cJSON_GetObjectItem(root, "paras");
                cJSON *status_obj = cJSON_GetObjectItem(para_obj, "alarm_light_state");
                if (status_obj != NULL) {
                    char *value = cJSON_GetStringValue(status_obj);
                    if (!strcmp(value, "on")) {
                        set_alarm_light_state(true);
                    } else if (!strcmp(value, "off")) {
                        set_alarm_light_state(false);
                    }
                }
            } else if (!strcmp(cmd_name_str, "beep_control")) {
                // 调用 smart_security.c 中定义的函数
                cJSON *para_obj = cJSON_GetObjectItem(root, "paras");
                cJSON *status_obj = cJSON_GetObjectItem(para_obj, "beep_state");
                if (status_obj != NULL) {
                    char *value = cJSON_GetStringValue(status_obj);
                    if (!strcmp(value, "on")) {
                        set_beep_state(true);
                    } else if (!strcmp(value, "off")) {
                        set_beep_state(false);
                    }
                }
            } else if (!strcmp(cmd_name_str, "auto_control")) {
                // 调用 smart_security.c 中定义的函数
                cJSON *para_obj = cJSON_GetObjectItem(root, "paras");
                cJSON *status_obj = cJSON_GetObjectItem(para_obj, "auto_state");
                if (status_obj != NULL) {
                    char *value = cJSON_GetStringValue(status_obj);
                    if (!strcmp(value, "on")) {
                        set_auto_state(true);
                    } else if (!strcmp(value, "off")) {
                        set_auto_state(false);
                    }
                }
            }
        }
    }

    cJSON_Delete(root);
}

/***************************************************************
* 函数名称: wait_message
* 说    明: 等待信息
* 参    数: 无
* 返 回 值: 无
***************************************************************/
int wait_message() {
    uint8_t rec = MQTTYield(&client, 5000);
    if (rec != 0) {
        mqttConnectFlag = 0;
    }
    if (mqttConnectFlag == 0) {
        return 0;
    }
    return 1;
}

/***************************************************************
* 函数名称: mqtt_init
* 说    明: mqtt初始化
* 参    数: 无
* 返 回 值: 无
***************************************************************/
void mqtt_init() {
    int rc;

    printf("Starting MQTT...\n");

    /*网络初始化*/
    NetworkInit(&network);

begin:
    /* 连接网络*/
    printf("NetworkConnect...\n");
    if (NetworkConnect(&network, HOST_ADDR, 1883) != 0) {
        printf("Network connect failed\n");
        osDelay(2000);
        goto begin;
    }

    printf("MQTTClientInit...\n");
    /*MQTT客户端初始化*/
    MQTTClientInit(&client, &network, 2000, sendBuf, sizeof(sendBuf), readBuf, sizeof(readBuf));

    MQTTString clientId = MQTTString_initializer;
    clientId.cstring = mqtt_devid;

    MQTTString userName = MQTTString_initializer;
    userName.cstring = mqtt_username;

    MQTTString password = MQTTString_initializer;
    password.cstring = mqtt_pwd;

    MQTTPacket_connectData data = MQTTPacket_connectData_initializer;
    data.clientID = clientId;
    data.username = userName;
    data.password = password;
    data.willFlag = 0;
    data.MQTTVersion = 4;
    data.keepAliveInterval = 60;
    data.cleansession = 1;

    printf("MQTTConnect...\n");
    rc = MQTTConnect(&client, &data);
    if (rc != 0) {
        printf("MQTTConnect: %d\n", rc);
        NetworkDisconnect(&network);
        MQTTDisconnect(&client);
        osDelay(2000);
        goto begin;
    }

    printf("MQTTSubscribe...\n");
    sprintf(subcribe_topic, "$oc/devices/%s/sys/commands/+", mqtt_devid);
    rc = MQTTSubscribe(&client, subcribe_topic, 0, mqtt_message_arrived);
    if (rc != 0) {
        printf("MQTTSubscribe: %d\n", rc);
        osDelay(2000);
        goto begin;
    }

    mqttConnectFlag = 1;
    printf("MQTT connection established successfully\n");
}

/***************************************************************
* 函数名称: mqtt_is_connected
* 说    明: mqtt连接状态
* 参    数: 无
* 返 回 值: unsigned int 状态
***************************************************************/
unsigned int mqtt_is_connected() { 
    return mqttConnectFlag; 
}

/***************************************************************
* 函数名称: iot_thread
* 说    明: iot线程
* 参    数: 无
* 返 回 值: 无
***************************************************************/
void iot_thread(void *args) {
    // return; // Disable MQTT
    uint8_t mac_address[6] = {0x00, 0xdc, 0xb6, 0x90, 0x01, 0x01};
    char ssid[32] = ROUTE_SSID;
    char password[32] = ROUTE_PASSWORD;
    WifiLinkedInfo wifi_info;

    printf("IoT thread started - initializing WiFi...\n");

    FlashDeinit();
    FlashInit();

    VendorSet(VENDOR_ID_WIFI_MODE, (unsigned char *)"STA", 3); // 配置为Wifi STA模式
    VendorSet(VENDOR_ID_MAC, mac_address, 6); // WiFi MAC地址
    VendorSet(VENDOR_ID_WIFI_ROUTE_SSID, (unsigned char *)ssid, sizeof(ssid));
    VendorSet(VENDOR_ID_WIFI_ROUTE_PASSWD, (unsigned char *)password, sizeof(password));

reconnect:
    SetWifiModeOff();
    int ret = SetWifiModeOn();
    if (ret != 0) {
        printf("SetWifiModeOn failed, ret = %d\n", ret);
        lcd_set_wifi_status(false);
        osDelay(5000);
        goto reconnect;
    }

    printf("Waiting for WiFi connection...\n");
    if (get_wifi_info(&wifi_info) != 0) {
        printf("WiFi connection failed, please check wifi config and the AP!\n");
        lcd_set_wifi_status(false);
        osDelay(5000);
        goto reconnect;
    }
    
    printf("WiFi connected, initializing MQTT...\n");
    lcd_set_wifi_status(true);
    mqtt_init();

    while (1) {
        if (!wait_message()) {
            printf("MQTT connection lost, reconnecting...\n");
            lcd_set_wifi_status(false);
            goto reconnect;
        }
        LOS_Msleep(100);
    }
}
