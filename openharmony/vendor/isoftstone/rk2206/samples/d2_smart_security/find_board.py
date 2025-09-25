#!/usr/bin/env python3
"""
简单的开发板扫描工具
扫描192.168.10.x网段查找D2开发板
"""

import socket
import threading
import time
from datetime import datetime

def scan_ip(ip, results):
    """扫描单个IP地址"""
    try:
        # 尝试连接到开发板可能使用的端口
        ports_to_check = [6666, 8888, 80, 22, 23, 9999]
        
        for port in ports_to_check:
            sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            sock.settimeout(1)
            result = sock.connect_ex((ip, port))
            
            if result == 0:
                results.append((ip, port))
                print(f"✅ 找到设备: {ip}:{port}")
                
                # 如果是6666端口，尝试发送测试消息
                if port == 6666:
                    try:
                        test_msg = "D2 Smart Security heartbeat:1"
                        sock.send(test_msg.encode('utf-8'))
                        response = sock.recv(1024).decode('utf-8')
                        print(f"   📨 响应: {response}")
                    except:
                        pass
                        
            sock.close()
            
    except Exception as e:
        pass

def scan_network():
    """扫描192.168.10.x网段"""
    print("🔍 扫描192.168.10.x网段查找D2开发板...")
    print("⏳ 这可能需要1-2分钟...")
    
    results = []
    threads = []
    
    # 扫描192.168.10.1-254
    for i in range(1, 255):
        ip = f"192.168.10.{i}"
        thread = threading.Thread(target=scan_ip, args=(ip, results))
        threads.append(thread)
        thread.start()
        
        # 限制并发线程数
        if len(threads) >= 50:
            for t in threads:
                t.join()
            threads = []
    
    # 等待剩余线程完成
    for thread in threads:
        thread.join()
    
    print(f"\n📋 扫描完成，找到 {len(results)} 个活跃设备:")
    for ip, port in results:
        print(f"   📍 {ip}:{port}")
    
    return results

def test_known_ips():
    """测试一些常见的开发板IP"""
    print("\n🔍 测试常见的开发板IP地址...")
    
    # 基于D2开发板的常见IP范围
    test_ips = [
        "192.168.10.100", "192.168.10.101", "192.168.10.102",
        "192.168.2.100", "192.168.2.101", "192.168.2.102", 
        "192.168.1.100", "192.168.1.101", "192.168.1.102",
        "192.168.0.100", "192.168.0.101", "192.168.0.102"
    ]
    
    found = []
    for ip in test_ips:
        try:
            sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            sock.settimeout(2)
            result = sock.connect_ex((ip, 6666))
            if result == 0:
                print(f"✅ 发现开发板: {ip}:6666")
                found.append(ip)
                
                # 尝试发送心跳
                try:
                    sock.send("TEST:100:Connection test".encode('utf-8'))
                    response = sock.recv(1024).decode('utf-8')
                    print(f"   📨 响应: {response}")
                except:
                    pass
            sock.close()
        except:
            pass
    
    return found

def monitor_for_connections():
    """监控端口6666等待开发板连接"""
    print("\n👁️  监控端口6666等待开发板连接...")
    print("⚡ 按Ctrl+C停止监控")
    
    try:
        server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        server.bind(('0.0.0.0', 6667))  # 使用6667端口避免冲突
        server.listen(5)
        server.settimeout(2)
        
        print("🔍 监听端口6667 (临时端口)...")
        
        start_time = time.time()
        while time.time() - start_time < 60:  # 监控1分钟
            try:
                client, addr = server.accept()
                timestamp = datetime.now().strftime("%H:%M:%S")
                print(f"[{timestamp}] 🔗 检测到连接: {addr}")
                
                try:
                    data = client.recv(1024)
                    if data:
                        message = data.decode('utf-8', errors='ignore')
                        print(f"[{timestamp}] 📨 数据: {message}")
                except:
                    pass
                    
                client.close()
                
            except socket.timeout:
                print(".", end="", flush=True)
                continue
            except KeyboardInterrupt:
                break
                
        server.close()
        print("\n⏰ 监控超时")
        
    except Exception as e:
        print(f"❌ 监控失败: {e}")

def main():
    print("🔍 D2开发板网络扫描工具")
    print("=" * 50)
    
    # 1. 测试常见IP
    found_boards = test_known_ips()
    
    if found_boards:
        print(f"\n🎉 找到 {len(found_boards)} 个可能的开发板!")
        for ip in found_boards:
            print(f"💡 开发板可能在: {ip}")
            print(f"💡 请修改配置文件中的 OC_SERVER_IP 为主机实际IP")
        return
    
    # 2. 如果没找到，扫描整个网段
    print("\n未找到常见IP，开始全网段扫描...")
    devices = scan_network()
    
    if not devices:
        print("\n❌ 未发现任何设备")
        print("\n💡 可能的问题:")
        print("1. 开发板未正确连接WiFi")
        print("2. 开发板在不同网段")
        print("3. 开发板程序未启动")
        print("4. 防火墙阻止连接")
        
        print("\n🔧 建议操作:")
        print("1. 检查开发板LED指示灯")
        print("2. 重启开发板")
        print("3. 检查WiFi密码: MF123456")
        print("4. 使用串口查看开发板日志")
    
    # 3. 监控连接尝试
    monitor_for_connections()

if __name__ == "__main__":
    main()
