#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Docker容器环境网络测试工具
测试容器到开发板的连通性
"""

import socket
import sys
import time

def test_tcp_connection(ip, port=8888, timeout=5):
    """测试TCP连接"""
    print(f"🔗 测试连接到 {ip}:{port}...")
    
    try:
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(timeout)
        
        start_time = time.time()
        result = sock.connect_ex((ip, port))
        end_time = time.time()
        
        sock.close()
        
        if result == 0:
            print(f"✅ 连接成功! 耗时: {(end_time - start_time)*1000:.1f}ms")
            return True
        else:
            print(f"❌ 连接失败 (错误代码: {result})")
            return False
            
    except socket.timeout:
        print(f"⏰ 连接超时 ({timeout}秒)")
        return False
    except Exception as e:
        print(f"❌ 连接异常: {e}")
        return False

def get_container_info():
    """获取容器网络信息"""
    print("🐳 容器网络信息:")
    
    try:
        # 获取容器IP
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
            s.connect(("8.8.8.8", 80))
            container_ip = s.getsockname()[0]
            print(f"   容器IP: {container_ip}")
    except:
        print("   无法获取容器IP")

def test_board_tcp_protocol(ip, port=8888):
    """测试开发板TCP协议"""
    print(f"\n📡 测试开发板TCP协议 {ip}:{port}...")
    
    try:
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(5)
        sock.connect((ip, port))
        
        # 发送测试命令 (GET_STATUS)
        test_command = bytes([0x01, 0x00, 0x00, 0x00])
        sock.send(test_command)
        
        # 接收响应
        response = sock.recv(1024)
        sock.close()
        
        if response:
            print(f"✅ 协议测试成功! 响应长度: {len(response)} 字节")
            print(f"   响应数据: {response.hex() if len(response) <= 20 else response[:20].hex() + '...'}")
            return True
        else:
            print("❌ 收到空响应")
            return False
            
    except Exception as e:
        print(f"❌ 协议测试失败: {e}")
        return False

def main():
    print("🔍 Docker容器网络连通性测试")
    print("=" * 50)
    
    # 显示容器信息
    get_container_info()
    
    # 目标开发板IP
    board_ip = "192.168.2.1"
    board_port = 8888
    
    print(f"\n🎯 目标开发板: {board_ip}:{board_port}")
    
    # 测试基本连接
    if test_tcp_connection(board_ip, board_port):
        # 如果基本连接成功，测试协议
        test_board_tcp_protocol(board_ip, board_port)
        
        print(f"\n💡 连接测试完成！您可以运行:")
        print(f"   python3 face_recognition_client.py --ip {board_ip}")
        
    else:
        print(f"\n❓ 网络连接失败的可能原因:")
        print("   1. 容器和开发板不在同一网络")
        print("   2. Docker网络配置限制")
        print("   3. 开发板TCP服务未启动")
        print("   4. 防火墙或网络策略阻止")
        
        print(f"\n🔧 建议解决方案:")
        print("   1. 使用 --network host 模式重启容器")
        print("   2. 配置Docker网络桥接")
        print("   3. 检查开发板网络设置")

if __name__ == "__main__":
    main()
