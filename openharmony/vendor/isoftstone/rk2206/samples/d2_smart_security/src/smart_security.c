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

#include "smart_security.h"
#include "system_config.h"
#include "image_alarm.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "los_task.h"

#include "iot_gpio.h"
#include "iot_pwm.h"
#include "mq2.h"
#include "lcd.h"
#include "config_network.h"

#define TASK_STACK_SIZE      (1024*10)

#define UART_BUFF_SIZE 1024

#define BEEP_PORT EPWMDEV_PWM5_M0
#define GPIO_ALARM_LIGHT GPIO0_PA5
#define GPIO_BODY_INDUCTION GPIO0_PA3

// 全局变量
const char *g_wifi_ssid = "沐梵民宿";
const char *g_wifi_password = "MF123456";
bool g_auto_mode = ALARM_CONFIG_AUTO_MODE;

// 状态变量
static bool body_induction_state = false;
static bool network_state = false;
static bool beep_state = false;
static bool alarm_light_state = false;
static bool auto_state = true;  // 默认开启自动模式
static double last_smoke_data = 0.0;
static bool last_body_state = false;
static float last_accel_magnitude = 0.0;
static UINT32 network_task_id = 0;

/***************************************************************
 * 函数名称: system_config_init
 * 说    明: 系统配置初始化
 * 参    数: 无
 * 返 回 值: 无
 ***************************************************************/
void system_config_init(void)
{
    g_wifi_ssid = WIFI_SSID;
    g_wifi_password = WIFI_PASSWORD;
    g_auto_mode = ALARM_CONFIG_AUTO_MODE;
}

/***************************************************************
 * 函数名称: mq2_init
 * 说    明: mq2初始化
 * 参    数: 无
 * 返 回 值: 无
 ***************************************************************/
void mq2_init(void)
{
    mq2_dev_init();
    mq2_ppm_calibration();
}

/***************************************************************
 * 函数名称: mq2_read_data
 * 说    明: 读取mq2传感器数据
 * 参    数: 无
 * 返 回 值: 无
 ***************************************************************/
void mq2_read_data(double *dat)
{
    *dat = get_mq2_ppm();
}

/***************************************************************
 * 函数名称: beep_dev_init
 * 说    明: 蜂鸣器初始化
 * 参    数: 无
 * 返 回 值: 无
 ***************************************************************/
void beep_dev_init(void)
{
    IoTPwmInit(BEEP_PORT);
}

/***************************************************************
 * 函数名称: beep_set_pwm
 * 说    明: 设置蜂鸣器PWM
 * 参    数: 无
 * 返 回 值: 无
 ***************************************************************/
void beep_set_pwm(unsigned int duty)
{
    IoTPwmStart(BEEP_PORT, duty, 1000);
}

/***************************************************************
 * 函数名称: beep_set_state
 * 说    明: 设置蜂鸣器状态
 * 参    数: bool state - 蜂鸣器状态
 * 返 回 值: 无
 ***************************************************************/
void beep_set_state(bool state)
{
    static bool last_state = false;

    if (state == last_state)
    {
        return;
    }

    // 检查系统配置中的蜂鸣器开关
    if (!is_beep_enabled()) {
        if (DEBUG_MODE) {
            printf("[蜂鸣器] 已在系统配置中禁用，跳过声音输出\n");
        }
        // 即使禁用蜂鸣器，也要更新状态变量
        last_state = state;
        beep_state = state;
        return;
    }

    if (state)
    {
        beep_set_pwm(BEEP_VOLUME_LEVEL);  // 使用配置的音量等级
        if (DEBUG_MODE) {
            printf("[蜂鸣器] 启动 - 音量等级: %d\n", BEEP_VOLUME_LEVEL);
        }
    }
    else
    {
        beep_set_pwm(1);
        IoTPwmStop(BEEP_PORT);
        if (DEBUG_MODE) {
            printf("[蜂鸣器] 停止\n");
        }
    }

    last_state = state;
    beep_state = state;  // 更新全局状态
}

/***************************************************************
 * 函数名称: alarm_light_init
 * 说    明: 报警灯初始化
 * 参    数: 无
 * 返 回 值: 无
 ***************************************************************/
void alarm_light_init(void)
{
    IoTGpioInit(GPIO_ALARM_LIGHT);
    IoTGpioSetDir(GPIO_ALARM_LIGHT, IOT_GPIO_DIR_OUT);
}

/***************************************************************
 * 函数名称: alarm_light_set_gpio
 * 说    明: 设置报警灯
 * 参    数: bool state - 警示灯状态
 * 返 回 值: 无
 ***************************************************************/
void alarm_light_set_gpio(bool state)
{
    static bool last_state = false;

    if (state == last_state)
    {
        return;
    }

    // 检查系统配置中的警示灯开关
    if (!is_alarm_light_enabled()) {
        if (DEBUG_MODE) {
            printf("[警示灯] 已在系统配置中禁用\n");
        }
        // 即使禁用警示灯，也要更新状态变量
        last_state = state;
        alarm_light_state = state;
        return;
    }

    if (state)
    {
        IoTGpioSetOutputVal(GPIO_ALARM_LIGHT, IOT_GPIO_VALUE1);
        if (DEBUG_MODE) {
            printf("[警示灯] 开启\n");
        }
    }
    else
    {
        IoTGpioSetOutputVal(GPIO_ALARM_LIGHT, IOT_GPIO_VALUE0);
        if (DEBUG_MODE) {
            printf("[警示灯] 关闭\n");
        }
    }

    last_state = state;
    alarm_light_state = state;  // 更新全局状态
}

/***************************************************************
 * 函数名称: body_induction_get_state
 * 说    明: 获取人体感应状态
 * 参    数: 无
 * 返 回 值: 无
 ***************************************************************/
void body_induction_get_state(bool *dat)
{
    IotGpioValue value = IOT_GPIO_VALUE0;

    IoTGpioGetInputVal(GPIO_BODY_INDUCTION, &value);

    if (value) 
    {
        *dat = true;
    }
    else
    {
        *dat = false;
    }
}

/***************************************************************
 * 函数名称: body_induction_dev_init
 * 说    明: 人体感应传感器初始化
 * 参    数: 无
 * 返 回 值: 无
 ***************************************************************/
void body_induction_dev_init(void)
{
    IoTGpioInit(GPIO_BODY_INDUCTION);
    IoTGpioSetDir(GPIO_BODY_INDUCTION, IOT_GPIO_DIR_IN);
}

/***************************************************************
 * 函数名称: lcd_dev_init
 * 说    明: lcd初始化
 * 参    数: 无
 * 返 回 值: 无
 ***************************************************************/
void lcd_dev_init(void)
{
    lcd_init();
    lcd_fill(0, 0, LCD_W, LCD_H, LCD_WHITE);
}

/***************************************************************
 * 函数名称: lcd_load_ui
 * 说    明: lcd加载ui
 * 参    数: 无
 * 返 回 值: 无
 ***************************************************************/
void lcd_load_ui(void)
{
    lcd_show_chinese(96, 0, (uint8_t *)"智慧安防", LCD_RED, LCD_WHITE, 32, 0);
    lcd_draw_line(0, 33, LCD_W, 33, LCD_BLACK);
    lcd_show_chinese(5, 34, (uint8_t *)"传感器数据", LCD_RED, LCD_WHITE, 24, 0);
    lcd_show_string(125, 34, (uint8_t *)": ", LCD_RED, LCD_WHITE, 24, 0);
    lcd_show_chinese(5, 58, (uint8_t *)"烟雾浓度", LCD_RED, LCD_WHITE, 24, 0);
    lcd_show_string(221, 58, (uint8_t *)"ppm", LCD_RED, LCD_WHITE, 24, 0);
    lcd_show_chinese(5, 82, (uint8_t *)"人体感应", LCD_RED, LCD_WHITE, 24, 0);
    lcd_show_string(101, 82, (uint8_t *)": ", LCD_RED, LCD_WHITE, 24, 0);
    // WiFi状态显示区域
    lcd_show_string(5, 106, (uint8_t *)"WiFi:", LCD_BLUE, LCD_WHITE, 16, 0);
    lcd_draw_line(0, 131, LCD_W, 131, LCD_BLACK);
    lcd_show_chinese(5, 132, (uint8_t *)"设备状态", LCD_RED, LCD_WHITE, 24, 0);
    lcd_show_string(101, 132, (uint8_t *)": ", LCD_RED, LCD_WHITE, 24, 0);
    lcd_show_chinese(5, 156, (uint8_t *)"蜂鸣器", LCD_RED, LCD_WHITE, 24, 0);
    lcd_show_string(77, 156, (uint8_t *)": ", LCD_RED, LCD_WHITE, 24, 0);
    lcd_show_chinese(5, 180, (uint8_t *)"报警灯", LCD_RED, LCD_WHITE, 24, 0);
    lcd_show_string(77, 180, (uint8_t *)": ", LCD_RED, LCD_WHITE, 24, 0);
    lcd_show_chinese(5, 204, (uint8_t *)"自动", LCD_RED, LCD_WHITE, 24, 0);
    lcd_show_string(53, 204, (uint8_t *)": ", LCD_RED, LCD_WHITE, 24, 0);
    lcd_show_chinese(5, 228, (uint8_t *)"人脸状态:", LCD_BLUE, LCD_WHITE, 24, 0);
}

/***************************************************************
 * 函数名称: lcd_set_ppm
 * 说    明: lcd设置烟雾浓度显示
 * 参    数: 无
 * 返 回 值: 无
 ***************************************************************/
void lcd_set_ppm(double ppm)
{
    uint8_t buf[50] = {0};

    sprintf((char *)buf, ": %.2f ", ppm);

    lcd_show_string(101, 58, buf, LCD_RED, LCD_WHITE, 24, 0);
}

/***************************************************************
 * 函数名称: lcd_set_body_induction
 * 说    明: lcd设置人体感应显示
 * 参    数: 无
 * 返 回 值: 无
 ***************************************************************/
void lcd_set_body_induction(bool body_induction)
{
    if (body_induction)
    {
        lcd_show_chinese(125, 82, (uint8_t *)"有人", LCD_RED, LCD_WHITE, 24, 0);
    }
    else
    {
        lcd_show_chinese(125, 82, (uint8_t *)"无人", LCD_RED, LCD_WHITE, 24, 0);
    }
}

/***************************************************************
 * 函数名称: lcd_set_beep_state
 * 说    明: lcd设置蜂鸣器状态
 * 参    数: 无
 * 返 回 值: 无
 ***************************************************************/
void lcd_set_beep_state(bool state)
{
    if (state)
    {
        lcd_show_chinese(101, 156, (uint8_t *)"开启", LCD_RED, LCD_WHITE, 24, 0);
    }
    else
    {
        lcd_show_chinese(101, 156, (uint8_t *)"关闭", LCD_RED, LCD_WHITE, 24, 0);
    }
}

/***************************************************************
 * 函数名称: lcd_set_alarm_light_state
 * 说    明: lcd设置警报灯状态
 * 参    数: 无
 * 返 回 值: 无
 ***************************************************************/
void lcd_set_alarm_light_state(bool state)
{
    if (state)
    {
        lcd_show_chinese(101, 180, (uint8_t *)"开启", LCD_RED, LCD_WHITE, 24, 0);
    }
    else
    {
        lcd_show_chinese(101, 180, (uint8_t *)"关闭", LCD_RED, LCD_WHITE, 24, 0);
    }
}

/***************************************************************
 * 函数名称: lcd_set_auto_state
 * 说    明: lcd设置自动模式状态
 * 参    数: 无
 * 返 回 值: 无
 ***************************************************************/
void lcd_set_auto_state(bool state)
{
    if (state)
    {
        lcd_show_chinese(101, 204, (uint8_t *)"开启", LCD_RED, LCD_WHITE, 24, 0);
    }
    else
    {
        lcd_show_chinese(101, 204, (uint8_t *)"关闭", LCD_RED, LCD_WHITE, 24, 0);
    }
}

/***************************************************************
* 函数名称: lcd_set_face_status
* 说    明: 在LCD上设置人脸识别状态
* 参    数: const ImageAlarmResult *result - 图像警报结果
* 返 回 值: 无
***************************************************************/
void lcd_set_face_status(const ImageAlarmResult *result)
{
    uint8_t buf[100] = {0};

    switch (result->type) {
        case ALARM_TYPE_FACE_KNOWN:
            sprintf((char *)buf, "Known - %s", result->person_name);
            lcd_show_string(125, 228, buf, LCD_GREEN, LCD_WHITE, 24, 1); // Clear background
            break;
        case ALARM_TYPE_FACE_UNKNOWN:
            lcd_show_chinese(125, 228, (uint8_t *)"UNKNOWN!", LCD_RED, LCD_WHITE, 24, 1); // Clear background
            break;
        case ALARM_TYPE_CLEAR:
             lcd_show_chinese(125, 228, (uint8_t *)"Safe", LCD_GREEN, LCD_WHITE, 24, 1); // Clear background
            break;
        default:
            // Clear the area if no specific face status
            lcd_fill(125, 228, LCD_W, 228 + 24, LCD_WHITE);
            break;
    }
}

/***************************************************************
* 函数名称: process_image_alarm
* 说    明: 处理图像警报结果
* 参    数: 无
* 返 回 值: 无
***************************************************************/
void process_image_alarm(void)
{
    ImageAlarmResult result;
    if (get_image_alarm_result(&result)) {
        // Display status on LCD
        lcd_set_face_status(&result);

        if (result.type == ALARM_TYPE_FACE_UNKNOWN) {
            // Trigger alarm for unknown face
            set_beep_state(true);
            set_alarm_light_state(true);
            printf("[ALARM] Unknown person detected!\n");
        } else if (result.type == ALARM_TYPE_FACE_KNOWN || result.type == ALARM_TYPE_CLEAR) {
            // Clear alarm for known face or no person
            set_beep_state(false);
            set_alarm_light_state(false);
            if (result.type == ALARM_TYPE_FACE_KNOWN) {
                printf("[INFO] Known person detected: %s\n", result.person_name);
            }
        }
    }
}

/***************************************************************
* 函数名称: lcd_set_wifi_status
* 说    明: lcd设置WiFi连接状态显示
* 参    数: bool connected WiFi连接状态
* 返 回 值: 无
***************************************************************/
void lcd_set_wifi_status(bool connected)
{
    network_state = connected;
    // 使用WiFi图标显示连接状态 (位置: x=280, y=5, 大小: 32x32)
    lcd_show_picture(280, 5, 32, 32, network_state ? img_wifi_on : img_wifi_off);
}

/***************************************************************
* 函数名称: lcd_set_network_state
* 说    明: 设置网络连接状态
* 参    数: int state 网络状态 (0-断开, 1-连接)
* 返 回 值: 无
***************************************************************/
void lcd_set_network_state(int state)
{
    network_state = (bool)state;
}

/***************************************************************
* 函数名称: get_beep_state
* 说    明: 获取蜂鸣器状态
* 参    数: 无
* 返 回 值: bool 蜂鸣器状态
***************************************************************/
bool get_beep_state(void)
{
    return beep_state;
}

/***************************************************************
* 函数名称: get_alarm_light_state
* 说    明: 获取警示灯状态
* 参    数: 无
* 返 回 值: bool 警示灯状态
***************************************************************/
bool get_alarm_light_state(void)
{
    return alarm_light_state;
}

/***************************************************************
* 函数名称: get_auto_state
* 说    明: 获取自动模式状态
* 参    数: 无
* 返 回 值: bool 自动模式状态
***************************************************************/
bool get_auto_state(void)
{
    return auto_state;
}

/***************************************************************
* 函数名称: get_last_smoke_data
* 说    明: 获取最后的烟雾数据
* 参    数: 无
* 返 回 值: double 烟雾浓度值
***************************************************************/
double get_last_smoke_data(void)
{
    return last_smoke_data;
}

/***************************************************************
* 函数名称: get_last_body_state
* 说    明: 获取最后的人体感应状态
* 参    数: 无
* 返 回 值: bool 人体感应状态
***************************************************************/
bool get_last_body_state(void)
{
    return last_body_state;
}

/***************************************************************
* 函数名称: get_last_accel_magnitude
* 说    明: 获取最后的加速度幅值
* 参    数: 无
* 返 回 值: float 加速度幅值
***************************************************************/
float get_last_accel_magnitude(void)
{
    return last_accel_magnitude;
}

/***************************************************************
* 函数名称: set_beep_state
* 说    明: 设置蜂鸣器状态
* 参    数: bool state 蜂鸣器状态
* 返 回 值: 无
***************************************************************/
void set_beep_state(bool state)
{
    beep_state = state;
    beep_set_state(state);  // 同时控制硬件
}

/***************************************************************
* 函数名称: set_alarm_light_state
* 说    明: 设置警示灯状态
* 参    数: bool state 警示灯状态
* 返 回 值: 无
***************************************************************/
void set_alarm_light_state(bool state)
{
    alarm_light_state = state;
    alarm_light_set_gpio(state);  // 同时控制硬件
}

/***************************************************************
* 函数名称: set_auto_state
* 说    明: 设置自动模式状态
* 参    数: bool state 自动模式状态
* 返 回 值: 无
***************************************************************/
void set_auto_state(bool state)
{
    auto_state = state;
}

/***************************************************************
* 函数名称: update_sensor_data
* 说    明: 更新传感器数据（用于TCP服务器获取最新数据）
* 参    数: double smoke 烟雾浓度, bool body 人体感应状态, float accel 加速度幅值
* 返 回 值: 无
***************************************************************/
void update_sensor_data(double smoke, bool body, float accel)
{
    last_smoke_data = smoke;
    last_body_state = body;
    last_accel_magnitude = accel;
}

/***************************************************************
* 函数名称: tcp_control_alarm
* 说    明: 根据TCP指令控制警报
* 参    数: const char* command - 从TCP服务器接收到的指令
* 返 回 值: 无
***************************************************************/
void tcp_control_alarm(const char* command)
{
    if (strcmp(command, "alarm_on") == 0) {
        set_beep_state(true);
        set_alarm_light_state(true);
        if (DEBUG_MODE) {
            printf("[TCP] Command 'alarm_on' received, turning alarm ON.\n");
        }
    } else if (strcmp(command, "alarm_off") == 0) {
        set_beep_state(false);
        set_alarm_light_state(false);
        if (DEBUG_MODE) {
            printf("[TCP] Command 'alarm_off' received, turning alarm OFF.\n");
        }
    } else {
        if (DEBUG_MODE) {
            printf("[TCP] Unknown command received: %s\n", command);
        }
    }
}

/***************************************************************
* 函数名称: network_and_tcp_init_thread
* 说    明: 网络和UDP初始化线程
* 参    数: void *arg - 任务参数
* 返 回 值: 无
***************************************************************/
void network_and_tcp_init_thread(void *arg)
{
    (void)arg; // 避免编译器警告
    printf("=== 启动UDP服务器初始化线程 ===\n");

    // 等待WiFi连接成功
    while (!is_wifi_connected()) {
        printf("WiFi尚未连接，正在等待...\n");
        LOS_Msleep(2000);
    }

    printf("WiFi已连接，正在启动UDP服务器...\n");

    // 初始化并启动UDP服务器
    if (udp_server_init() != 0) {
        printf("UDP服务器初始化失败!\n");
        return;
    }

    if (udp_server_start() != 0) {
        printf("UDP服务器启动失败!\n");
        return;
    }

    printf("UDP服务器已成功启动。\n");
}


/***************************************************************
* 函数名称: smart_security_example
* 说    明: 智慧安防示例函数
* 参    数: 无
* 返 回 值: 无
***************************************************************/
void smart_security_example(void)
{
    // 系统配置初始化
    system_config_init();

    // LCD初始化
    lcd_dev_init();

    // 蜂鸣器初始化
    beep_dev_init();

    // 报警灯初始化
    alarm_light_init();

    // 人体感应器初始化
    body_induction_dev_init();

    // MQ2传感器初始化
    mq2_init();

    // 加载初始界面
    lcd_load_ui();

    // 创建网络和UDP初始化任务
    printf("正在创建网络和UDP初始化任务...\n");
    TSK_INIT_PARAM_S network_task_param = {0};
    network_task_param.pfnTaskEntry = (TSK_ENTRY_FUNC)network_and_tcp_init_thread;
    network_task_param.uwStackSize = 4096;
    network_task_param.pcName = "network_and_udp_init";
    network_task_param.usTaskPrio = 25;
    UINT32 ret = LOS_TaskCreate(&network_task_id, &network_task_param);
    if (ret != LOS_OK) {
        printf("网络和UDP初始化任务创建失败!\n");
    }
    else {
        printf("网络和UDP初始化任务创建成功\n");
    }

    printf("智慧安防系统初始化完成\n");
}
