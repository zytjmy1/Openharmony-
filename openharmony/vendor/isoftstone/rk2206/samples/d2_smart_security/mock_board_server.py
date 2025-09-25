#!/usr/bin/env python3
"""
模拟D2开发板的图像报警服务，用于测试图像处理系统
"""

import socket
import threading
from datetime import datetime

def handle_image_command(command):
    """处理图像报警命令"""
    parts = command.strip().split(':')
    if len(parts) < 2:
        return "STATUS:1,ACTION:0,MSG:Invalid format"
    
    alarm_type = parts[0]
    confidence = int(parts[1]) if parts[1].isdigit() else 0
    description = parts[2] if len(parts) > 2 else ""
    
    print(f"🖼️  图像检测: {alarm_type}, 置信度: {confidence}%, 描述: {description}")
    
    # 模拟报警决策
    if confidence >= 60:
        if alarm_type in ['FIRE', 'SMOKE']:
            action = 3  # 高优先级
            message = "Fire alarm triggered"
            print("🚨 触发火灾报警!")
        elif alarm_type in ['INTRUSION', 'UNKNOWN']:
            action = 2  # 中优先级  
            message = "Intrusion alarm triggered"
            print("⚠️  触发入侵报警!")
        elif alarm_type == 'PERSON':
            if confidence >= 80:
                action = 1  # 低优先级
                message = "Person detected"
                print("👤 检测到人员")
            else:
                action = 0
                message = "Low confidence detection"
        elif alarm_type == 'FACE':
            action = 0
            message = "Known face - no alarm"
            print("😊 识别已知人员，无需报警")
        elif alarm_type == 'CLEAR':
            action = 0
            message = "All clear"
            print("✅ 清除报警状态")
        else:
            action = 0
            message = "Unknown alarm type"
    else:
        action = 0
        message = "Low confidence - no action"
        print(f"📊 置信度过低({confidence}%)，不采取行动")
    
    return f"STATUS:0,ACTION:{action},MSG:{message}"

def start_mock_board_server():
    """启动模拟开发板服务器"""
    server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    server.bind(('0.0.0.0', 9999))
    server.listen(5)
    
    print("🤖 模拟D2开发板图像报警服务已启动")
    print("📡 监听端口: 9999")
    print("⏰ 等待图像处理系统连接...")
    print("=" * 50)
    
    try:
        while True:
            client, addr = server.accept()
            print(f"📱 图像处理系统已连接: {addr[0]}:{addr[1]}")
            
            try:
                while True:
                    data = client.recv(1024).decode('utf-8')
                    if not data:
                        break
                    
                    timestamp = datetime.now().strftime('%H:%M:%S')
                    print(f"[{timestamp}] 📨 接收命令: {data.strip()}")
                    
                    response = handle_image_command(data)
                    client.send(response.encode('utf-8'))
                    print(f"[{timestamp}] 📤 发送响应: {response}")
                    print("-" * 40)
                    
            except Exception as e:
                print(f"❌ 客户端处理错误: {e}")
            finally:
                client.close()
                print(f"🔌 图像处理系统断开连接: {addr[0]}:{addr[1]}")
                
    except KeyboardInterrupt:
        print("\n⚡ 收到停止信号")
    finally:
        server.close()
        print("🛑 模拟服务器已停止")

if __name__ == "__main__":
    start_mock_board_server()
