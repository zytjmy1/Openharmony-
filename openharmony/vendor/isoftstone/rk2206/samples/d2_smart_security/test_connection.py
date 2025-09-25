#!/usr/bin/env python3
import socket
import time
import sys

def test_connection(ip, port, max_retries=5):
    print(f"测试连接到 {ip}:{port}")
    
    for i in range(max_retries):
        try:
            print(f"尝试 {i+1}/{max_retries}...")
            s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            s.settimeout(3)
            result = s.connect_ex((ip, port))
            
            if result == 0:
                print(f"✓ 连接成功！开发板的TCP服务器正在运行")
                s.close()
                return True
            else:
                print(f"✗ 连接失败，错误代码: {result}")
                
        except Exception as e:
            print(f"✗ 连接异常: {e}")
        
        if i < max_retries - 1:
            print("等待3秒后重试...")
            time.sleep(3)
    
    print("所有连接尝试均失败")
    return False

if __name__ == "__main__":
    if test_connection("192.168.10.19", 8888):
        print("\n开发板TCP服务器正常运行，可以运行人脸识别客户端")
    else:
        print("\n开发板TCP服务器未响应，请检查:")
        print("1. 开发板是否已正确烧录新固件")
        print("2. 开发板是否已连接到网络")
        print("3. 是否需要重启开发板")
