#!/usr/bin/env python3
"""
TCP客户端测试工具
模拟d2开发板向TCP服务器发送安防数据
"""

import socket
import time
import json
import random
from datetime import datetime

def test_tcp_client():
    """测试TCP客户端连接"""
    server_host = '127.0.0.1'  # 本地服务器
    server_port = 6666
    
    print(f"🔗 连接到TCP服务器 {server_host}:{server_port}")
    
    try:
        # 创建socket连接
        client_socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        client_socket.connect((server_host, server_port))
        
        print("✅ TCP连接成功建立")
        
        # 模拟发送安防数据
        for i in range(5):
            # 模拟安防状态数据
            security_data = {
                "type": "security_status",
                "timestamp": datetime.now().isoformat(),
                "data": {
                    "smoke_ppm": round(random.uniform(300, 1200), 2),
                    "body_detected": random.choice([True, False]),
                    "accel_magnitude": round(random.uniform(0.8, 2.5), 2),
                    "beep_state": random.choice([True, False]),
                    "light_state": random.choice([True, False]),
                    "auto_mode": True
                }
            }
            
            # 发送JSON数据
            message = f"D2 Security Data #{i+1}: {json.dumps(security_data)}"
            client_socket.send(message.encode('utf-8'))
            print(f"📤 发送: {message[:50]}...")
            
            # 接收响应
            response = client_socket.recv(1024)
            print(f"📨 响应: {response.decode('utf-8')}")
            
            time.sleep(2)
        
        # 发送心跳包
        heartbeat_msg = "D2 Smart Security heartbeat:1"
        client_socket.send(heartbeat_msg.encode('utf-8'))
        print(f"💗 心跳: {heartbeat_msg}")
        
        response = client_socket.recv(1024)
        print(f"💗 心跳响应: {response.decode('utf-8')}")
        
        client_socket.close()
        print("🔌 连接已关闭")
        
    except Exception as e:
        print(f"❌ TCP客户端测试失败: {e}")

def main():
    print("🧪 D2智能安防TCP客户端测试工具")
    print("=" * 50)
    print("功能:")
    print("  - 连接到本地TCP服务器")
    print("  - 模拟发送安防状态数据")
    print("  - 验证TCP通信流程")
    print("=" * 50)
    
    test_tcp_client()

if __name__ == "__main__":
    main()
