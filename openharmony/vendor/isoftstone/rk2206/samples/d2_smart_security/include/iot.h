#ifndef _IOT_H_
#define _IOT_H_

#include <stdbool.h>

typedef struct
{
    double smoke;           // 烟雾浓度 (ppm)
    bool body;              // 人体感应
    double acceleration;    // 加速度大小 (g)
    bool beep_state;        // 蜂鸣器状态
    bool alarm_light_state; // 警报灯状态
    bool auto_state;        // 自动模式状态
} e_iot_data;

void iot_thread(void *args);
int wait_message();
void mqtt_init();
unsigned int mqtt_is_connected();
void send_msg_to_mqtt(e_iot_data *iot_data);

#endif // _IOT_H_
