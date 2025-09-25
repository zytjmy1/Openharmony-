#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
简单的UDP测试脚本
用于测试与开发板的基本通信
"""

import socket
import json
import time

def test_face_alert():
    """测试人脸报警功能"""
    # 开发板配置
    board_ip = "192.168.10.21"
    board_port = 8888
    
    try:
        # 创建UDP socket
        sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        
        # 构造人脸报警数据
        alert_data = {
            "type": "face_alert",
            "face_id": "unknown_person",
            "confidence": 0.85,
            "timestamp": int(time.time()),
            "message": "检测到非法人脸"
        }
        
        # 发送数据
        message = json.dumps(alert_data, ensure_ascii=False)
        print(f"发送报警数据: {message}")
        
        sock.sendto(message.encode('utf-8'), (board_ip, board_port))
        sock.close()
        
        print("人脸报警信号发送成功！")
        print("开发板应该会:")
        print("1. 蜂鸣器响3秒")
        print("2. 报警灯亮3秒") 
        print("3. LCD显示报警信息")
        
    except Exception as e:
        print(f"发送失败: {e}")

def test_normal_face():
    """测试正常人脸识别"""
    board_ip = "192.168.10.21"
    board_port = 8888
    
    try:
        sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        
        # 构造正常人脸数据
        normal_data = {
            "face_id": "张三",
            "timestamp": int(time.time())
        }
        
        message = json.dumps(normal_data, ensure_ascii=False)
        print(f"发送正常数据: {message}")
        
        sock.sendto(message.encode('utf-8'), (board_ip, board_port))
        sock.close()
        
        print("正常人脸数据发送成功！")
        print("LCD应该显示: Welcome 张三")
        
    except Exception as e:
        print(f"发送失败: {e}")

def main():
    print("UDP通信测试程序")
    print("请确保开发板已连接WiFi (IP: 192.168.10.21)")
    print()
    
    while True:
        print("选择测试:")
        print("1. 测试人脸报警")
        print("2. 测试正常人脸识别")
        print("3. 退出")
        
        choice = input("请输入选择 (1-3): ")
        
        if choice == "1":
            test_face_alert()
        elif choice == "2":
            test_normal_face()
        elif choice == "3":
            break
        else:
            print("无效选择")
        
        print()

if __name__ == "__main__":
    main()
