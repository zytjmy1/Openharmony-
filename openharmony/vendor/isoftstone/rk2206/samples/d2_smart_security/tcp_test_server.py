#!/usr/bin/env python3
"""
简单的TCP服务器，用于测试d2开发板的TCP客户端连接
监听在192.168.10.13:6666，接收来自开发板的数据
"""

import socket
import threading
import time
import json
from datetime import datetime

class SimpleTCPServer:
    def __init__(self, host='0.0.0.0', port=6666):
        self.host = host
        self.port = port
        self.server_socket = None
        self.running = False
        self.clients = []
        
    def start(self):
        """启动TCP服务器"""
        try:
            self.server_socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            self.server_socket.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
            self.server_socket.bind((self.host, self.port))
            self.server_socket.listen(5)
            self.running = True
            
            print(f"🚀 TCP服务器已启动")
            print(f"📡 监听地址: {self.host}:{self.port}")
            print(f"⏰ 启动时间: {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}")
            print("=" * 50)
            
            while self.running:
                try:
                    client_socket, client_address = self.server_socket.accept()
                    client_thread = threading.Thread(
                        target=self.handle_client,
                        args=(client_socket, client_address)
                    )
                    client_thread.daemon = True
                    client_thread.start()
                    
                except Exception as e:
                    if self.running:
                        print(f"❌ 接受连接失败: {e}")
                        
        except Exception as e:
            print(f"❌ 服务器启动失败: {e}")
        finally:
            self.stop()
    
    def handle_client(self, client_socket, client_address):
        """处理客户端连接"""
        print(f"📱 新客户端连接: {client_address[0]}:{client_address[1]}")
        self.clients.append(client_address)
        
        try:
            while self.running:
                # 接收数据
                data = client_socket.recv(1024)
                if not data:
                    break
                    
                message = data.decode('utf-8', errors='ignore').strip()
                timestamp = datetime.now().strftime('%H:%M:%S')
                
                print(f"[{timestamp}] 📨 来自 {client_address[0]}: {message}")
                
                # 默认不回复
                response = None
                
                # 解析消息类型
                if "heartbeat" in message.lower():
                    response = f"Heartbeat ACK from server at {timestamp}"
                elif "status" in message.lower():
                    response = f"Status received at {timestamp}"
                elif "security" in message.lower():
                    response = f"Security data received at {timestamp}"
                elif "ack" in message.lower():
                    # 收到ACK，仅记录，不回复，避免循环
                    print(f"[{timestamp}] 🤫 收到客户端ACK，不回复。")
                else:
                    # 收到未知消息，仅记录，不回复
                    print(f"[{timestamp}] 🤔 收到未知消息，不回复: {message}")

                # 如果有响应内容，则发送
                if response:
                    client_socket.send(response.encode('utf-8'))
                    print(f"[{timestamp}] 📤 回复: {response}")
                
        except Exception as e:
            print(f"❌ 客户端处理错误: {e}")
        finally:
            print(f"🔌 客户端断开: {client_address[0]}:{client_address[1]}")
            if client_address in self.clients:
                self.clients.remove(client_address)
            client_socket.close()
    
    def stop(self):
        """停止服务器"""
        self.running = False
        if self.server_socket:
            self.server_socket.close()
        print("\n🛑 TCP服务器已停止")

def main():
    server = SimpleTCPServer('0.0.0.0', 6666)
    
    print("🔧 D2智能安防系统TCP测试服务器")
    print("=" * 50)
    print("功能:")
    print("  - 监听TCP连接在端口6666")
    print("  - 接收开发板安防数据")
    print("  - 发送确认响应")
    print("  - 支持多客户端连接")
    print("\n按 Ctrl+C 停止服务器")
    print("=" * 50)
    
    try:
        server.start()
    except KeyboardInterrupt:
        print("\n⚡ 收到停止信号")
        server.stop()

if __name__ == "__main__":
    main()
