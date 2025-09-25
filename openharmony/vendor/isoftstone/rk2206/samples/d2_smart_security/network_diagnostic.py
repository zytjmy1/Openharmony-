#!/usr/bin/env python3
"""
网络连接诊断工具
用于排查开发板网络连接问题
"""

import socket
import subprocess
import time
import threading
from datetime import datetime

def check_host_network():
    """检查主机网络配置"""
    print("🔍 检查主机网络配置...")
    
    try:
        # 检查主机IP地址
        result = subprocess.run(['hostname', '-I'], capture_output=True, text=True)
        if result.returncode == 0:
            host_ips = result.stdout.strip().split()
            print(f"📡 主机IP地址: {host_ips}")
            
            # 检查是否包含192.168.10.13
            if '192.168.10.13' in host_ips:
                print("✅ 主机IP配置正确 (192.168.10.13)")
            else:
                print("⚠️  主机IP不是192.168.10.13，开发板可能无法连接")
                print("💡 建议检查网络配置或修改开发板配置中的服务器IP")
        
        # 检查网络接口
        result = subprocess.run(['ip', 'addr', 'show'], capture_output=True, text=True)
        if result.returncode == 0:
            print("\n🔍 网络接口信息:")
            lines = result.stdout.split('\n')
            for line in lines:
                if 'inet ' in line and ('192.168' in line or '10.' in line):
                    print(f"   {line.strip()}")
                    
    except Exception as e:
        print(f"❌ 网络检查失败: {e}")

def scan_network_for_board():
    """扫描网络查找开发板"""
    print("\n🔍 扫描网络查找开发板...")
    
    # 常见的局域网段
    network_ranges = [
        "192.168.1",
        "192.168.2", 
        "192.168.10",
        "192.168.0",
        "10.0.0"
    ]
    
    found_devices = []
    
    for network in network_ranges:
        print(f"🔎 扫描网段: {network}.x")
        
        # 快速扫描前10个IP
        for i in range(1, 11):
            ip = f"{network}.{i}"
            try:
                # 尝试连接到可能的开发板端口
                sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
                sock.settimeout(0.5)
                
                # 检查常见端口
                for port in [6666, 8888, 80, 22]:
                    result = sock.connect_ex((ip, port))
                    if result == 0:
                        found_devices.append((ip, port))
                        print(f"✅ 发现设备: {ip}:{port}")
                        break
                        
                sock.close()
            except:
                pass
    
    if found_devices:
        print(f"\n📋 发现 {len(found_devices)} 个可能的设备:")
        for ip, port in found_devices:
            print(f"   📍 {ip}:{port}")
    else:
        print("\n❌ 未发现任何设备")
    
    return found_devices

def test_tcp_server_status():
    """测试TCP服务器状态"""
    print("\n🔍 检查TCP服务器状态...")
    
    try:
        # 检查服务器是否在监听
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.bind(('0.0.0.0', 6667))  # 测试端口
        sock.close()
        print("✅ 端口6666应该可用")
        
        # 尝试连接到自己的服务器
        try:
            client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            client.settimeout(2)
            result = client.connect_ex(('192.168.10.13', 6666))
            if result == 0:
                print("✅ TCP服务器在192.168.10.13:6666正常运行")
                client.close()
            else:
                print("❌ 无法连接到192.168.10.13:6666")
        except Exception as e:
            print(f"❌ 连接测试失败: {e}")
            
    except Exception as e:
        print(f"❌ 端口检查失败: {e}")

def check_wifi_network():
    """检查WiFi网络配置"""
    print("\n🔍 检查WiFi网络...")
    
    # 检查是否能ping通常见的网关
    gateways = ['192.168.1.1', '192.168.2.1', '192.168.10.1', '10.0.0.1']
    
    for gateway in gateways:
        try:
            result = subprocess.run(['ping', '-c', '1', '-W', '2', gateway], 
                                  capture_output=True, text=True)
            if result.returncode == 0:
                print(f"✅ 网关 {gateway} 可达")
                
                # 如果找到网关，扫描该网段
                network = '.'.join(gateway.split('.')[:-1])
                print(f"🔎 扫描网段 {network}.x...")
                
                for i in range(2, 255):
                    ip = f"{network}.{i}"
                    try:
                        # 快速ping测试
                        result = subprocess.run(['ping', '-c', '1', '-W', '1', ip], 
                                              capture_output=True, text=True)
                        if result.returncode == 0:
                            print(f"📍 发现设备: {ip}")
                    except:
                        pass
                break
        except:
            pass

def suggest_solutions():
    """提供解决方案建议"""
    print("\n💡 问题排查建议:")
    print("=" * 60)
    
    print("1. 检查开发板网络连接:")
    print("   - 确认开发板已连接到WiFi: '沐梵民宿'")
    print("   - 检查WiFi密码是否正确: 'MF123456'")
    print("   - 观察开发板LED指示灯，确认网络连接状态")
    
    print("\n2. 检查网络配置:")
    print("   - 确认主机和开发板在同一网段")
    print("   - 检查主机IP是否为192.168.10.13")
    print("   - 如果不是，需要修改开发板配置或主机IP")
    
    print("\n3. 检查开发板程序:")
    print("   - 确认已烧录最新固件")
    print("   - 检查串口输出（如果可用）")
    print("   - 重启开发板尝试重新连接")
    
    print("\n4. 网络调试命令:")
    print("   - 查看主机IP: hostname -I")
    print("   - 扫描网络: nmap -sn 192.168.1.0/24")
    print("   - 测试连接: telnet <开发板IP> 6666")

def monitor_connections():
    """监控连接尝试"""
    print("\n👁️  启动连接监控 (按Ctrl+C停止)...")
    
    try:
        # 创建监听socket
        server = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
        server.bind(('0.0.0.0', 6666))
        server.listen(5)
        server.settimeout(1)  # 1秒超时，允许键盘中断
        
        print("🔍 监听端口6666，等待开发板连接...")
        
        while True:
            try:
                client, addr = server.accept()
                timestamp = datetime.now().strftime("%H:%M:%S")
                print(f"[{timestamp}] 🔗 检测到连接: {addr}")
                
                # 接收一些数据看看是什么
                client.settimeout(5)
                try:
                    data = client.recv(1024)
                    if data:
                        message = data.decode('utf-8', errors='ignore')
                        print(f"[{timestamp}] 📨 接收数据: {message}")
                except:
                    pass
                    
                client.close()
                
            except socket.timeout:
                continue
            except KeyboardInterrupt:
                break
                
        server.close()
        
    except Exception as e:
        print(f"❌ 监控失败: {e}")

def main():
    print("🔧 D2智能安防系统 - 网络连接诊断工具")
    print("=" * 60)
    
    # 基础网络检查
    check_host_network()
    
    # 扫描网络
    found_devices = scan_network_for_board()
    
    # 检查TCP服务器
    test_tcp_server_status()
    
    # WiFi网络检查
    check_wifi_network()
    
    # 提供建议
    suggest_solutions()
    
    # 选择下一步
    print("\n" + "=" * 60)
    print("选择下一步操作:")
    print("1. 启动连接监控 (等待开发板连接)")
    print("2. 修改配置文件")
    print("3. 退出")
    
    try:
        choice = input("\n请选择 (1-3): ").strip()
        
        if choice == '1':
            monitor_connections()
        elif choice == '2':
            print("\n📝 需要修改的配置文件:")
            print("   /home/openharmony/vendor/isoftstone/rk2206/samples/d2_smart_security/include/system_config.h")
            print("   修改 OC_SERVER_IP 为实际的主机IP地址")
        
    except KeyboardInterrupt:
        print("\n⚡ 用户中断")

if __name__ == "__main__":
    main()
