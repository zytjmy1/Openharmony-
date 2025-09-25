#!/usr/bin/env python3
"""
快速测试脚本 - 验证TCP图像识别报警系统
"""

import socket
import time
import threading

def test_tcp_connection():
    """测试TCP连接到开发板模拟器"""
    print("🔌 测试TCP连接...")
    
    try:
        # 连接到主机服务器
        client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        client.connect(('192.168.10.13', 6666))
        
        print("✅ TCP连接成功!")
        
        # 发送测试消息
        test_message = "TEST:100:Connection test"
        client.send(test_message.encode('utf-8'))
        print(f"📤 发送: {test_message}")
        
        # 接收响应
        response = client.recv(1024).decode('utf-8')
        print(f"📨 响应: {response}")
        
        client.close()
        return True
        
    except Exception as e:
        print(f"❌ 连接失败: {e}")
        return False

def send_image_detection_test():
    """发送图像检测测试数据"""
    test_cases = [
        ("FIRE", 95, "Fire detected in kitchen"),
        ("SMOKE", 80, "Smoke alarm triggered"),  
        ("INTRUSION", 90, "Unknown person detected"),
        ("PERSON", 85, "Person in living room"),
        ("CLEAR", 100, "All systems normal")
    ]
    
    print("\n🧪 开始图像检测测试...")
    
    try:
        client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        client.connect(('192.168.10.13', 6666))
        
        for i, (detection_type, confidence, description) in enumerate(test_cases):
            message = f"{detection_type}:{confidence}:{description}"
            
            print(f"\n📋 测试 {i+1}/{len(test_cases)}: {message}")
            client.send(message.encode('utf-8'))
            
            # 接收响应
            response = client.recv(1024).decode('utf-8')
            print(f"📨 开发板响应: {response}")
            
            time.sleep(2)  # 等待2秒观察开发板反应
            
        client.close()
        print("\n✅ 图像检测测试完成!")
        
    except Exception as e:
        print(f"❌ 测试失败: {e}")

def main():
    print("🎥 D2智能安防系统 - TCP图像识别报警测试")
    print("=" * 60)
    
    # 测试1: 基础TCP连接
    if not test_tcp_connection():
        print("\n❌ 基础连接测试失败，请检查:")
        print("1. 主机TCP服务器是否在192.168.10.13:6666运行")
        print("2. 网络连接是否正常")
        return
    
    # 测试2: 图像检测数据发送
    print("\n" + "="*60)
    send_image_detection_test()
    
    print("\n" + "="*60)
    print("✅ 测试完成!")
    print("\n预期结果:")
    print("- 开发板应该在收到FIRE/SMOKE时触发高优先级报警")
    print("- 开发板应该在收到INTRUSION时触发中优先级报警") 
    print("- 开发板应该在收到PERSON时触发低优先级提示")
    print("- 开发板应该在收到CLEAR时清除所有报警")

if __name__ == "__main__":
    main()
