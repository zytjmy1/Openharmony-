#error "COMPILING THIS FILE"

#include "udp_server.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "lwip/sockets.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "cJSON.h"
#include "lcd.h"
#include "smart_security.h"

#define UDP_SERVER_PORT 8888
#define UDP_BUFFER_SIZE 1024

// 外部变量声明
extern bool alarm_light_state;
extern bool beep_state;
extern bool auto_state;

static void UdpServerHandler(void)
{
    int sockfd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_addr_len = sizeof(client_addr);
    char buffer[UDP_BUFFER_SIZE];

    // 等待WiFi连接
    printf("Waiting for WiFi connection...\n");
    while (1) {
        if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) >= 0) {
            break;
        }
        printf("Socket creation failed, retrying in 5 seconds...\n");
        osDelay(5000);
    }

    printf("Socket created successfully\n");

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(UDP_SERVER_PORT);

    if (bind(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        printf("Failed to bind\n");
        close(sockfd);
        return;
    }

    printf("UDP server listening on port %d\n", UDP_SERVER_PORT);

    while (1) {
        int recv_len = recvfrom(sockfd, buffer, UDP_BUFFER_SIZE - 1, 0, 
                               (struct sockaddr *)&client_addr, &client_addr_len);
        if (recv_len > 0) {
            buffer[recv_len] = '\0';
            printf("Received UDP data: %s\n", buffer);
            
            cJSON *root = cJSON_Parse(buffer);
            if (root != NULL) {
                // 检查消息类型
                cJSON *type_item = cJSON_GetObjectItem(root, "type");
                
                if (type_item != NULL && cJSON_IsString(type_item)) {
                    char *msg_type = type_item->valuestring;
                    
                    if (strcmp(msg_type, "face_alert") == 0) {
                        // 人脸报警处理
                        printf("Face alert received! Triggering alarm...\n");
                        
                        // 强制开启报警（忽略auto_state）
                        alarm_light_state = true;
                        beep_state = true;
                        printf("Alarm triggered!\n");
                        
                        // 获取人脸ID和消息
                        cJSON *face_id_item = cJSON_GetObjectItem(root, "face_id");
                        cJSON *message_item = cJSON_GetObjectItem(root, "message");
                        
                        if (face_id_item != NULL && cJSON_IsString(face_id_item)) {
                            char *face_id = face_id_item->valuestring;
                            printf("Unknown face detected: %s\n", face_id);
                            
                            // LCD显示报警信息
                            lcd_show_string(20, 100, (uint8_t*)"ALERT!", LCD_RED, LCD_WHITE, 24, 0);
                            lcd_show_string(20, 124, (uint8_t*)face_id, LCD_RED, LCD_WHITE, 16, 0);
                        }
                        
                        if (message_item != NULL && cJSON_IsString(message_item)) {
                            char *message = message_item->valuestring;
                            printf("Alert message: %s\n", message);
                        }
                        
                        // 报警持续3秒后自动关闭
                        osDelay(3000);
                        alarm_light_state = false;
                        beep_state = false;
                        printf("Alarm stopped.\n");
                        
                        // 清除LCD报警信息
                        lcd_show_string(20, 100, (uint8_t*)"      ", LCD_WHITE, LCD_WHITE, 24, 0);
                        lcd_show_string(20, 124, (uint8_t*)"      ", LCD_WHITE, LCD_WHITE, 16, 0);
                        
                    } else {
                        // 处理其他类型消息（正常人脸识别等）
                        cJSON *face_id_item = cJSON_GetObjectItem(root, "face_id");
                        if (face_id_item != NULL && cJSON_IsString(face_id_item)) {
                            char *face_id = face_id_item->valuestring;
                            printf("Recognized face: %s\n", face_id);
                            lcd_show_string(20, 40, (uint8_t*)"Welcome", LCD_RED, LCD_WHITE, 16, 0);
                            lcd_show_string(20, 60, (uint8_t*)face_id, LCD_RED, LCD_WHITE, 16, 0);
                        }
                    }
                } else {
                    // 兼容旧格式（只有face_id）
                    cJSON *face_id_item = cJSON_GetObjectItem(root, "face_id");
                    if (face_id_item != NULL && cJSON_IsString(face_id_item)) {
                        char *face_id = face_id_item->valuestring;
                        printf("Recognized face: %s\n", face_id);
                        lcd_show_string(20, 40, (uint8_t*)"Welcome", LCD_RED, LCD_WHITE, 16, 0);
                        lcd_show_string(20, 60, (uint8_t*)face_id, LCD_RED, LCD_WHITE, 16, 0);
                    }
                }
                cJSON_Delete(root);
            }
        }
    }

    close(sockfd);
}

int UdpServerTask(void *arg)
{
    (void)arg;
    UdpServerHandler();
    return 0;
}
