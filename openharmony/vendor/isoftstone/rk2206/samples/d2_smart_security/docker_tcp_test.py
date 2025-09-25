#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
Docker容器专用 - 简化TCP测试客户端
适用于无法直接连接开发板的容器环境
"""

import socket
import struct
import time
import sys

class DockerTCPClient:
    def __init__(self, ip="192.168.2.1", port=8888):
        self.ip = ip
        self.port = port
        self.socket = None
        
    def connect(self, timeout=10):
        """连接到开发板"""
        print(f"🔗 尝试连接到开发板 {self.ip}:{self.port}...")
        
        try:
            self.socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            self.socket.settimeout(timeout)
            self.socket.connect((self.ip, self.port))
            print("✅ 连接成功!")
            return True
            
        except socket.timeout:
            print(f"⏰ 连接超时 ({timeout}秒)")
            return False
        except ConnectionRefused:
            print("🚫 连接被拒绝 - 检查开发板是否运行TCP服务")
            return False
        except OSError as e:
            if "Network is unreachable" in str(e):
                print("🌐 网络不可达 - Docker容器可能无法访问目标网段")
                print("💡 建议:")
                print("   1. 使用 docker run --network host 重启容器")
                print("   2. 或配置Docker网络桥接")
            else:
                print(f"❌ 网络错误: {e}")
            return False
        except Exception as e:
            print(f"❌ 连接失败: {e}")
            return False
    
    def send_command(self, cmd_type, param1=0, param2=0):
        """发送命令到开发板"""
        if not self.socket:
            print("❌ 未连接到开发板")
            return False
            
        try:
            # 构造命令包: [cmd_type, param1, param2, reserved]
            command = struct.pack('BBBB', cmd_type, param1, param2, 0)
            
            print(f"📤 发送命令: type={cmd_type}, param1={param1}, param2={param2}")
            self.socket.send(command)
            
            # 接收响应
            response = self.socket.recv(1024)
            if response:
                print(f"📥 收到响应: {response.hex()} (长度: {len(response)})")
                return True
            else:
                print("❌ 收到空响应")
                return False
                
        except Exception as e:
            print(f"❌ 命令发送失败: {e}")
            return False
    
    def test_commands(self):
        """测试基本命令"""
        print("\n🧪 测试基本命令...")
        
        # 测试状态查询
        print("1. 测试状态查询 (GET_STATUS)...")
        self.send_command(1)  # GET_STATUS
        
        time.sleep(1)
        
        # 测试报警控制
        print("2. 测试报警控制 (SET_ALARM)...")
        self.send_command(2, 1)  # SET_ALARM ON
        
        time.sleep(1)
        
        # 关闭报警
        print("3. 关闭报警...")
        self.send_command(2, 0)  # SET_ALARM OFF
    
    def close(self):
        """关闭连接"""
        if self.socket:
            self.socket.close()
            self.socket = None
            print("🔌 连接已关闭")

def main():
    print("🐳 Docker容器 TCP 测试客户端")
    print("=" * 40)
    
    # 从命令行参数获取IP，默认使用开发板IP
    ip = sys.argv[1] if len(sys.argv) > 1 else "192.168.2.1"
    
    client = DockerTCPClient(ip)
    
    # 尝试连接
    if client.connect():
        try:
            # 测试命令
            client.test_commands()
            
            print("\n✅ TCP通信测试完成!")
            print("💡 如果看到这里说明网络连接正常，可以尝试运行人脸识别客户端")
            
        except KeyboardInterrupt:
            print("\n⚠️ 用户中断测试")
        except Exception as e:
            print(f"\n❌ 测试过程中出错: {e}")
        finally:
            client.close()
    else:
        print("\n❌ 无法连接到开发板")
        print("\n🔧 Docker容器网络问题解决方案:")
        print("1. 检查开发板是否在运行且TCP服务已启动")
        print("2. 确认开发板IP地址 (当前尝试: {})".format(ip))
        print("3. 如果可能，使用主机网络模式重启容器:")
        print("   docker run --network host -it <container_name>")
        print("4. 或者配置Docker网络桥接到主机网络")

if __name__ == "__main__":
    main()
