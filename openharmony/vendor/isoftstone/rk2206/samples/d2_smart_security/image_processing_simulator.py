#!/usr/bin/env python3
"""
摄像头图像处理模拟器
模拟摄像头图像处理系统，向d2开发板发送处理结果
"""

import socket
import time
import random
import json
from datetime import datetime

class ImageProcessingSimulator:
    def __init__(self, board_ip='192.168.10.13', board_port=9999):
        self.board_ip = board_ip
        self.board_port = board_port
        self.socket = None
        self.connected = False
        
    def connect(self):
        """连接到开发板"""
        try:
            self.socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            self.socket.connect((self.board_ip, self.board_port))
            self.connected = True
            print(f"✅ 连接到开发板成功: {self.board_ip}:{self.board_port}")
            return True
        except Exception as e:
            print(f"❌ 连接到开发板失败: {e}")
            return False
    
    def disconnect(self):
        """断开连接"""
        if self.socket:
            self.socket.close()
            self.connected = False
            print("🔌 已断开连接")
    
    def send_alarm(self, alarm_type, confidence, description=""):
        """发送报警信息到开发板"""
        if not self.connected:
            print("❌ 未连接到开发板")
            return False
        
        try:
            # 构造命令字符串
            command = f"{alarm_type}:{confidence}:{description}"
            self.socket.send(command.encode('utf-8'))
            
            # 接收响应
            response = self.socket.recv(1024).decode('utf-8')
            print(f"📤 发送: {command}")
            print(f"📨 响应: {response.strip()}")
            return True
            
        except Exception as e:
            print(f"❌ 发送失败: {e}")
            self.connected = False
            return False
    
    def simulate_detection_sequence(self):
        """模拟一系列检测场景"""
        scenarios = [
            # (alarm_type, confidence, description, wait_time)
            ("PERSON", 85, "Person detected in area A", 3),
            ("UNKNOWN", 75, "Unknown person at entrance", 5),
            ("FIRE", 95, "Fire detected in room 1", 8),
            ("CLEAR", 100, "All clear", 5),
            ("SMOKE", 80, "Smoke detected near window", 6),
            ("INTRUSION", 90, "Intrusion detected at door", 4),
            ("FACE", 88, "Known person recognized", 3),
            ("CLEAR", 100, "Normal state restored", 2)
        ]
        
        print("🎬 开始模拟图像处理检测序列...")
        print("=" * 60)
        
        for i, (alarm_type, confidence, description, wait_time) in enumerate(scenarios):
            print(f"\n📋 场景 {i+1}/{len(scenarios)}: {description}")
            
            if self.send_alarm(alarm_type, confidence, description):
                print(f"⏱️  等待 {wait_time} 秒...")
                time.sleep(wait_time)
            else:
                print("❌ 发送失败，停止模拟")
                break
        
        print("\n🎬 模拟序列完成")

def test_image_processing():
    """测试图像处理系统"""
    print("🎥 D2智能安防图像处理模拟器")
    print("=" * 50)
    print("功能:")
    print("  - 连接到开发板图像报警服务")
    print("  - 模拟各种图像检测结果")
    print("  - 测试报警触发机制")
    print("=" * 50)
    
    simulator = ImageProcessingSimulator()
    
    # 连接到开发板
    if not simulator.connect():
        print("无法连接到开发板，请确保：")
        print("1. 开发板已启动并连接到网络")
        print("2. 图像报警服务正在运行 (端口9999)")
        print("3. 网络连接正常")
        return
    
    try:
        # 交互式模式
        print("\n🎮 交互式模式 (输入 'auto' 进入自动模式, 'quit' 退出):")
        print("命令格式: <TYPE>:<CONFIDENCE> (例如: FIRE:95)")
        print("支持的类型: PERSON, FIRE, SMOKE, INTRUSION, FACE, UNKNOWN, CLEAR")
        
        while True:
            user_input = input("\n> ").strip()
            
            if user_input.lower() == 'quit':
                break
            elif user_input.lower() == 'auto':
                simulator.simulate_detection_sequence()
            elif ':' in user_input:
                try:
                    parts = user_input.split(':')
                    alarm_type = parts[0].upper()
                    confidence = int(parts[1])
                    description = parts[2] if len(parts) > 2 else f"{alarm_type} detected"
                    simulator.send_alarm(alarm_type, confidence, description)
                except (ValueError, IndexError):
                    print("❌ 格式错误，请使用: TYPE:CONFIDENCE[:DESCRIPTION]")
            else:
                print("❌ 无效命令")
                
    except KeyboardInterrupt:
        print("\n⚡ 收到中断信号")
    finally:
        simulator.disconnect()

if __name__ == "__main__":
    test_image_processing()
