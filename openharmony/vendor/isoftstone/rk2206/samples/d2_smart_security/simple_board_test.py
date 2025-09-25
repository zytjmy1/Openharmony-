#!/usr/bin/env python3
"""
简单的开发板连接测试工具
测试与D2智能安防开发板的数据传输
"""

import socket
import time
import sys

def test_board_connection(board_ip, port):
    """测试与开发板的连接"""
    print(f"🔍 测试连接到开发板: {board_ip}:{port}")
    
    try:
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(5)  # 5秒超时
        result = sock.connect_ex((board_ip, port))
        
        if result == 0:
            print(f"✅ 成功连接到开发板 {board_ip}:{port}")
            
            # 发送测试消息
            test_message = "PERSON:85:Test detection from PC"
            sock.send(test_message.encode())
            print(f"📤 发送测试消息: {test_message}")
            
            # 接收响应
            try:
                response = sock.recv(1024).decode()
                print(f"📨 开发板响应: {response}")
            except:
                print("⚠️  没有收到响应")
                
            sock.close()
            return True
        else:
            print(f"❌ 无法连接到开发板 {board_ip}:{port}")
            return False
            
    except Exception as e:
        print(f"❌ 连接失败: {e}")
        return False

def main():
    print("🎯 D2智能安防开发板连接测试工具")
    print("=" * 50)
    
    # 配置参数 - 根据您的实际网络情况修改
    configs = [
        ("192.168.10.13", 9999),  # 容器IP - 图像报警端口
        ("192.168.1.100", 9999),  # 常见IP1
        ("192.168.0.100", 9999),  # 常见IP2
        ("192.168.10.13", 9999),    # 配置文件中的静态IP
    ]
    
    success = False
    for board_ip, port in configs:
        if test_board_connection(board_ip, port):
            success = True
            break
        time.sleep(1)
    
    if not success:
        print("\n📋 使用指南:")
        print("1. 确保开发板已烧录程序并启动")
        print("2. 检查开发板WiFi连接状态")
        print("3. 确认PC和开发板在同一网络")
        print("4. 验证开发板IP地址是否正确")
        print("\n💡 提示: 可修改脚本中的IP地址配置")

if __name__ == "__main__":
    main()
