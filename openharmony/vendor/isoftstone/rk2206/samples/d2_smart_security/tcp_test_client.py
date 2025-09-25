#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
简单的TCP测试客户端
用于测试与开发板的TCP通信
"""

import socket
import struct
import time
import sys

class SimpleTCPClient:
    def __init__(self, host='192.168.1.100', port=8888):
        self.host = host
        self.port = port
        self.socket = None
    
    def connect(self):
        """连接到开发板"""
        try:
            self.socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            self.socket.connect((self.host, self.port))
            print(f"成功连接到 {self.host}:{self.port}")
            return True
        except Exception as e:
            print(f"连接失败: {e}")
            return False
    
    def send_command(self, cmd_type, param1=0, param2=0, data=""):
        """发送命令到开发板"""
        if not self.socket:
            print("未连接到服务器")
            return False
        
        try:
            # 构建命令包
            # typedef struct {
            #     uint8_t cmd_type;
            #     uint8_t param1;
            #     uint8_t param2;
            #     uint8_t reserved;
            #     char data[64];
            # } tcp_command_t;
            
            command_data = struct.pack('BBBB', cmd_type, param1, param2, 0)
            data_bytes = data.encode('utf-8')[:64]
            command_data += data_bytes + b'\x00' * (64 - len(data_bytes))
            
            self.socket.send(command_data)
            print(f"发送命令: type={cmd_type}, param1={param1}, param2={param2}, data='{data}'")
            
            # 尝试接收响应
            try:
                response = self.socket.recv(1024)
                if response:
                    print(f"收到响应: {response[:20]}...")
            except socket.timeout:
                print("未收到响应")
            
            return True
        except Exception as e:
            print(f"发送命令失败: {e}")
            return False
    
    def close(self):
        """关闭连接"""
        if self.socket:
            self.socket.close()
            self.socket = None

def main():
    if len(sys.argv) < 2:
        print("使用方法:")
        print("  python3 tcp_test_client.py <开发板IP> [端口]")
        print("")
        print("命令测试:")
        print("  1 - 获取状态")
        print("  2 - 设置报警 (param1: 0=关闭, 1=开启)")
        print("  3 - 设置自动模式 (param1: 0=关闭, 1=开启)")
        print("  4 - 蜂鸣器控制 (param1: 0=关闭, 1=开启)")
        print("  5 - 警示灯控制 (param1: 0=关闭, 1=开启)")
        print("  6 - 获取传感器数据")
        print("  7 - 心跳包")
        return
    
    host = sys.argv[1]
    port = int(sys.argv[2]) if len(sys.argv) > 2 else 8888
    
    client = SimpleTCPClient(host, port)
    
    if not client.connect():
        return
    
    try:
        while True:
            print("\n=== TCP命令测试 ===")
            print("1. 获取状态")
            print("2. 触发报警")
            print("3. 开启自动模式")
            print("4. 开启蜂鸣器")
            print("5. 开启警示灯")
            print("6. 获取传感器数据")
            print("7. 发送心跳")
            print("0. 退出")
            
            choice = input("请选择命令 (0-7): ").strip()
            
            if choice == '0':
                break
            elif choice == '1':
                client.send_command(1, 0, 0, "GET_STATUS")
            elif choice == '2':
                client.send_command(2, 1, 1, "ALARM_ON")
            elif choice == '3':
                client.send_command(3, 1, 0, "AUTO_MODE_ON")
            elif choice == '4':
                client.send_command(4, 1, 0, "BEEP_ON")
            elif choice == '5':
                client.send_command(5, 1, 0, "LIGHT_ON")
            elif choice == '6':
                client.send_command(6, 0, 0, "GET_SENSOR")
            elif choice == '7':
                client.send_command(7, 0, 0, "HEARTBEAT")
            else:
                print("无效选择")
            
            time.sleep(0.5)
    
    except KeyboardInterrupt:
        print("\n用户中断")
    finally:
        client.close()

if __name__ == "__main__":
    main()
