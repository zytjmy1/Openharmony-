#!/usr/bin/env python3
"""
主机端TCP服务器
用于在192.168.10.13:6666端口接收开发板连接，并向开发板发送图像处理结果
"""

import socket
import threading
import time
import json
from datetime import datetime

class HostTcpServer:
    def __init__(self, host='0.0.0.0', port=6666):
        self.host = host
        self.port = port
        self.server_socket = None
        self.clients = []
        self.running = False
        
    def start_server(self):
        """启动TCP服务器"""
        try:
            self.server_socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            self.server_socket.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
            self.server_socket.bind((self.host, self.port))
            self.server_socket.listen(5)
            self.running = True
            
            print(f"🚀 主机TCP服务器启动成功")
            print(f"📡 监听地址: {self.host}:{self.port}")
            print(f"⏰ 启动时间: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}")
            print("=" * 60)
            
            while self.running:
                try:
                    client_socket, client_address = self.server_socket.accept()
                    print(f"🔗 新设备连接: {client_address[0]}:{client_address[1]}")
                    
                    # 为每个客户端创建线程
                    client_thread = threading.Thread(
                        target=self.handle_client,
                        args=(client_socket, client_address)
                    )
                    client_thread.daemon = True
                    client_thread.start()
                    
                except OSError:
                    if self.running:
                        print("❌ 服务器Socket错误")
                    break
                    
        except Exception as e:
            print(f"❌ 启动服务器失败: {e}")
            
    def handle_client(self, client_socket, client_address):
        """处理客户端连接"""
        client_info = f"{client_address[0]}:{client_address[1]}"
        self.clients.append((client_socket, client_info))
        
        try:
            while self.running:
                # 接收开发板发送的数据
                data = client_socket.recv(1024)
                if not data:
                    break
                    
                message = data.decode('utf-8').strip()
                timestamp = datetime.now().strftime('%H:%M:%S')
                
                print(f"[{timestamp}] 📨 {client_info}: {message}")
                
                # 如果是心跳消息，发送响应
                if "heartbeat" in message.lower():
                    response = "HEARTBEAT_ACK:Server received"
                    client_socket.send(response.encode('utf-8'))
                    
        except Exception as e:
            print(f"❌ 处理客户端 {client_info} 时出错: {e}")
        finally:
            client_socket.close()
            self.clients = [(s, i) for s, i in self.clients if i != client_info]
            print(f"🔌 设备断开连接: {client_info}")
            
    def send_image_result(self, detection_type, confidence, description=""):
        """向所有连接的开发板发送图像处理结果"""
        if not self.clients:
            print("⚠️  没有连接的开发板")
            return False
            
        # 构造消息格式：TYPE:CONFIDENCE:DESCRIPTION
        message = f"{detection_type}:{confidence}:{description}"
        timestamp = datetime.now().strftime('%H:%M:%S')
        
        sent_count = 0
        for client_socket, client_info in self.clients[:]:  # 复制列表避免修改时出错
            try:
                client_socket.send(message.encode('utf-8'))
                print(f"[{timestamp}] 📤 发送到 {client_info}: {message}")
                sent_count += 1
            except Exception as e:
                print(f"❌ 发送到 {client_info} 失败: {e}")
                # 移除断开的客户端
                self.clients.remove((client_socket, client_info))
                
        return sent_count > 0
        
    def stop_server(self):
        """停止服务器"""
        print("\n🛑 正在关闭服务器...")
        self.running = False
        
        # 关闭所有客户端连接
        for client_socket, client_info in self.clients:
            try:
                client_socket.close()
            except:
                pass
        self.clients.clear()
        
        # 关闭服务器socket
        if self.server_socket:
            self.server_socket.close()
        print("✅ 服务器已关闭")

def interactive_mode(server):
    """交互式模式，允许用户手动发送图像处理结果"""
    print("\n🎮 交互式模式已启动")
    print("📝 命令格式: <类型>:<置信度>[:<描述>]")
    print("📋 支持的类型: FIRE, SMOKE, INTRUSION, PERSON, FACE, UNKNOWN, CLEAR")
    print("💡 示例: FIRE:95:Fire detected in room 1")
    print("⚡ 输入 'quit' 退出, 'help' 查看帮助, 'demo' 运行演示序列")
    print("-" * 60)
    
    demo_scenarios = [
        ("PERSON", 85, "Person detected in area A"),
        ("UNKNOWN", 75, "Unknown person at entrance"),
        ("FIRE", 95, "Fire detected in room 1"),
        ("CLEAR", 100, "All clear"),
        ("SMOKE", 80, "Smoke detected near window"),
        ("INTRUSION", 90, "Intrusion detected at door"),
        ("FACE", 88, "Known person recognized"),
        ("CLEAR", 100, "Normal state restored")
    ]
    
    while True:
        try:
            user_input = input("\n> ").strip()
            
            if user_input.lower() == 'quit':
                break
            elif user_input.lower() == 'help':
                print("📋 可用命令:")
                print("  FIRE:95:Fire detected      - 火灾检测")
                print("  SMOKE:80:Smoke alarm       - 烟雾检测")
                print("  INTRUSION:90:Intrusion     - 入侵检测")
                print("  PERSON:85:Person detected  - 人员检测")
                print("  FACE:88:Known person       - 人脸识别")
                print("  UNKNOWN:75:Unknown person  - 未知人员")
                print("  CLEAR:100:All clear        - 清除报警")
                continue
            elif user_input.lower() == 'demo':
                print("🎬 运行演示序列...")
                for i, (det_type, conf, desc) in enumerate(demo_scenarios):
                    print(f"📋 场景 {i+1}/{len(demo_scenarios)}: {desc}")
                    if server.send_image_result(det_type, conf, desc):
                        print(f"✅ 发送成功")
                    else:
                        print(f"❌ 发送失败")
                    time.sleep(2)
                print("🎬 演示序列完成")
                continue
            elif ':' in user_input:
                try:
                    parts = user_input.split(':')
                    detection_type = parts[0].upper()
                    confidence = int(parts[1])
                    description = parts[2] if len(parts) > 2 else f"{detection_type} detected"
                    
                    if server.send_image_result(detection_type, confidence, description):
                        print(f"✅ 发送成功")
                    else:
                        print(f"❌ 发送失败")
                        
                except (ValueError, IndexError) as e:
                    print(f"❌ 格式错误: {e}")
                    print("📝 正确格式: TYPE:CONFIDENCE[:DESCRIPTION]")
            else:
                print("❌ 无效命令，输入 'help' 查看帮助")
                
        except KeyboardInterrupt:
            break
        except Exception as e:
            print(f"❌ 处理命令时出错: {e}")

def main():
    """主函数"""
    print("🏠 D2智能安防系统 - 主机端TCP服务器")
    print("=" * 60)
    print("功能:")
    print("  - 在端口6666监听开发板连接")
    print("  - 接收开发板心跳和状态数据")
    print("  - 向开发板发送图像处理结果")
    print("  - 模拟摄像头AI检测系统")
    print("=" * 60)
    
    # 创建服务器实例
    server = HostTcpServer(host='0.0.0.0', port=6666)
    
    # 在后台线程启动服务器
    server_thread = threading.Thread(target=server.start_server)
    server_thread.daemon = True
    server_thread.start()
    
    # 等待服务器启动
    time.sleep(1)
    
    try:
        # 启动交互式模式
        interactive_mode(server)
    except KeyboardInterrupt:
        print("\n⚡ 收到中断信号")
    finally:
        server.stop_server()

if __name__ == "__main__":
    main()
