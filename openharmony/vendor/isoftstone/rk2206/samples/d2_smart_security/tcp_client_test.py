#!/usr/bin/env python3
"""
TCP客户端测试工具
用于测试d2智慧安防开发板的TCP服务器功能
"""

import socket
import struct
import json
import time
import sys

# TCP服务器配置
SERVER_IP = "192.168.100.100"  # 请根据实际开发板IP地址修改
SERVER_PORT = 8888

# TCP命令类型
TCP_CMD_GET_STATUS = 1    # 获取安防状态
TCP_CMD_SET_ALARM = 2     # 设置警报状态
TCP_CMD_SET_AUTO = 3      # 设置自动模式
TCP_CMD_BEEP_CONTROL = 4  # 蜂鸣器控制
TCP_CMD_LIGHT_CONTROL = 5 # 警示灯控制
TCP_CMD_GET_SENSOR = 6    # 获取传感器数据
TCP_CMD_HEARTBEAT = 7     # 心跳包

def pack_command(cmd_type, param1=0, param2=0, data=""):
    """打包命令"""
    # 命令结构: cmd_type(1) + param1(1) + param2(1) + reserved(1) + data(64)
    data_bytes = data.encode('utf-8')[:64]
    data_padded = data_bytes + b'\x00' * (64 - len(data_bytes))
    
    return struct.pack('BBBB64s', cmd_type, param1, param2, 0, data_padded)

def unpack_response(data):
    """解包响应"""
    if len(data) < 68:  # cmd_type(1) + status(1) + data_len(2) + data(64)
        return None
    
    cmd_type, status, data_len = struct.unpack('BBH', data[:4])
    response_data = data[4:4+64].decode('utf-8', errors='ignore').rstrip('\x00')
    
    return {
        'cmd_type': cmd_type,
        'status': status,
        'data_len': data_len,
        'data': response_data
    }

def send_command(sock, cmd_type, param1=0, param2=0, data=""):
    """发送命令并接收响应"""
    try:
        command = pack_command(cmd_type, param1, param2, data)
        sock.send(command)
        
        response_data = sock.recv(1024)
        response = unpack_response(response_data)
        
        return response
    except Exception as e:
        print(f"发送命令失败: {e}")
        return None

def main():
    print("=== d2智慧安防TCP客户端测试工具 ===")
    print(f"连接到服务器: {SERVER_IP}:{SERVER_PORT}")
    
    try:
        # 创建socket连接
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(10)  # 10秒超时
        sock.connect((SERVER_IP, SERVER_PORT))
        print("TCP连接建立成功！")
        
        while True:
            print("\n请选择操作:")
            print("1. 获取系统状态")
            print("2. 设置警报 (蜂鸣器+警示灯)")
            print("3. 设置自动模式")
            print("4. 控制蜂鸣器")
            print("5. 控制警示灯")
            print("6. 获取传感器数据")
            print("7. 发送心跳包")
            print("8. 连续监控状态")
            print("0. 退出")
            
            choice = input("输入选择 (0-8): ").strip()
            
            if choice == '0':
                break
            elif choice == '1':
                print("获取系统状态...")
                response = send_command(sock, TCP_CMD_GET_STATUS)
                if response:
                    print(f"响应状态: {'成功' if response['status'] == 0 else '失败'}")
                    print(f"数据: {response['data']}")
                
            elif choice == '2':
                beep = input("蜂鸣器开启? (y/n): ").lower() == 'y'
                light = input("警示灯开启? (y/n): ").lower() == 'y'
                response = send_command(sock, TCP_CMD_SET_ALARM, 1 if beep else 0, 1 if light else 0)
                if response:
                    print(f"设置警报 - {response['data']}")
                
            elif choice == '3':
                auto = input("自动模式开启? (y/n): ").lower() == 'y'
                response = send_command(sock, TCP_CMD_SET_AUTO, 1 if auto else 0)
                if response:
                    print(f"设置自动模式 - {response['data']}")
                
            elif choice == '4':
                beep = input("蜂鸣器开启? (y/n): ").lower() == 'y'
                response = send_command(sock, TCP_CMD_BEEP_CONTROL, 1 if beep else 0)
                if response:
                    print(f"蜂鸣器控制 - {response['data']}")
                
            elif choice == '5':
                light = input("警示灯开启? (y/n): ").lower() == 'y'
                response = send_command(sock, TCP_CMD_LIGHT_CONTROL, 1 if light else 0)
                if response:
                    print(f"警示灯控制 - {response['data']}")
                
            elif choice == '6':
                print("获取传感器数据...")
                response = send_command(sock, TCP_CMD_GET_SENSOR)
                if response:
                    print(f"传感器数据: {response['data']}")
                
            elif choice == '7':
                response = send_command(sock, TCP_CMD_HEARTBEAT)
                if response:
                    print(f"心跳响应: {response['data']}")
                
            elif choice == '8':
                print("开始连续监控状态 (按Ctrl+C停止)...")
                try:
                    while True:
                        response = send_command(sock, TCP_CMD_GET_SENSOR)
                        if response:
                            print(f"[{time.strftime('%H:%M:%S')}] {response['data']}")
                        time.sleep(2)
                except KeyboardInterrupt:
                    print("\n停止监控")
            
            else:
                print("无效选择，请重试")
    
    except socket.timeout:
        print("连接超时，请检查开发板IP地址和网络连接")
    except ConnectionRefusedError:
        print("连接被拒绝，请检查开发板是否运行TCP服务器")
    except Exception as e:
        print(f"连接错误: {e}")
    finally:
        try:
            sock.close()
        except:
            pass
        print("连接已关闭")

if __name__ == "__main__":
    if len(sys.argv) > 1:
        SERVER_IP = sys.argv[1]
        print(f"使用指定IP地址: {SERVER_IP}")
    
    main()
