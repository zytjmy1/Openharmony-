#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
D2智能安防系统 - 网络配置助手
帮助用户配置开发板IP地址和测试网络连接
"""

import socket
import subprocess
import sys
import argparse
import ipaddress
import threading
import time
from pathlib import Path

def print_banner():
    """打印程序标题"""
    print("🌐 D2智能安防系统 - 网络配置助手")
    print("=" * 50)

def get_local_network_info():
    """获取本机网络信息"""
    print("\n📡 本机网络信息:")
    try:
        # 获取本机IP地址
        s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
        s.connect(("8.8.8.8", 80))
        local_ip = s.getsockname()[0]
        s.close()
        
        print(f"   本机IP: {local_ip}")
        
        # 计算网段
        network = ipaddress.ip_network(f"{local_ip}/24", strict=False)
        print(f"   网段: {network}")
        
        return local_ip, str(network.network_address), str(network.netmask)
    except Exception as e:
        print(f"   ❌ 获取网络信息失败: {e}")
        return None, None, None

def test_ip_connectivity(ip, port=8888, timeout=2):
    """测试IP地址的连通性"""
    try:
        # Ping测试
        result = subprocess.run(['ping', '-c', '1', '-W', str(timeout), ip], 
                              capture_output=True, text=True)
        ping_success = result.returncode == 0
        
        # TCP端口测试
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(timeout)
        tcp_success = sock.connect_ex((ip, port)) == 0
        sock.close()
        
        return ping_success, tcp_success
    except Exception:
        return False, False

def scan_network_range(network_base, start=1, end=254, port=8888):
    """扫描网段寻找开发板"""
    print(f"\n🔍 扫描网段 {network_base}.{start}-{end}...")
    found_devices = []
    threads = []
    lock = threading.Lock()
    
    def scan_ip(ip_suffix):
        ip = f"{network_base}.{ip_suffix}"
        ping_ok, tcp_ok = test_ip_connectivity(ip, port, timeout=1)
        
        if ping_ok or tcp_ok:
            with lock:
                status = "TCP" if tcp_ok else "PING"
                found_devices.append((ip, status))
                print(f"   ✅ 发现设备: {ip} ({status})")
    
    # 创建线程池扫描
    for i in range(start, min(end + 1, 255)):
        thread = threading.Thread(target=scan_ip, args=(i,))
        threads.append(thread)
        thread.start()
        
        # 限制并发线程数
        if len(threads) >= 20:
            for t in threads:
                t.join()
            threads = []
    
    # 等待剩余线程完成
    for thread in threads:
        thread.join()
    
    print(f"\n📊 扫描完成，发现 {len(found_devices)} 个设备")
    return found_devices

def test_board_communication(ip, port=8888):
    """测试与开发板的通信"""
    print(f"\n🔗 测试与开发板 {ip}:{port} 的通信...")
    
    try:
        # 创建TCP连接
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(5)
        sock.connect((ip, port))
        
        # 发送测试命令 (GET_STATUS)
        test_data = bytes([0x01, 0x00, 0x00, 0x00])  # GET_STATUS命令
        sock.send(test_data)
        
        # 接收响应
        response = sock.recv(4)
        sock.close()
        
        if len(response) >= 4:
            print("   ✅ 通信测试成功！")
            print(f"   📦 响应数据: {response.hex()}")
            return True
        else:
            print("   ❌ 响应数据异常")
            return False
            
    except socket.timeout:
        print("   ⏰ 连接超时")
        return False
    except ConnectionRefused:
        print("   🚫 连接被拒绝")
        return False
    except Exception as e:
        print(f"   ❌ 通信失败: {e}")
        return False

def update_board_ip_config(new_ip):
    """更新开发板代码中的IP配置"""
    config_file = Path("include/system_config.h")
    
    if not config_file.exists():
        print(f"   ❌ 配置文件未找到: {config_file}")
        return False
    
    try:
        # 读取配置文件
        content = config_file.read_text()
        
        # 替换IP地址定义
        import re
        pattern = r'#define\s+BOARD_STATIC_IP\s+"[^"]*"'
        new_line = f'#define BOARD_STATIC_IP "{new_ip}"'
        
        if re.search(pattern, content):
            new_content = re.sub(pattern, new_line, content)
            config_file.write_text(new_content)
            print(f"   ✅ 已更新配置文件中的IP地址为: {new_ip}")
            print("   ⚠️  需要重新编译并烧录固件")
            return True
        else:
            print("   ❌ 未找到IP配置项")
            return False
            
    except Exception as e:
        print(f"   ❌ 更新配置失败: {e}")
        return False

def interactive_ip_config():
    """交互式IP配置"""
    print("\n⚙️  IP地址配置选项:")
    print("1. 使用默认IP (192.168.1.100)")
    print("2. 输入自定义IP地址")
    print("3. 自动扫描网络")
    print("4. 修改固件中的IP配置")
    
    choice = input("\n请选择 (1-4): ").strip()
    
    if choice == "1":
        return "192.168.1.100"
    
    elif choice == "2":
        while True:
            ip = input("请输入IP地址: ").strip()
            try:
                ipaddress.ip_address(ip)
                return ip
            except ValueError:
                print("❌ 无效的IP地址格式，请重新输入")
    
    elif choice == "3":
        local_ip, network_base, _ = get_local_network_info()
        if network_base:
            # 提取网段前缀 (例如 192.168.1)
            network_prefix = ".".join(network_base.split(".")[:-1])
            devices = scan_network_range(network_prefix)
            
            if devices:
                print("\n发现的设备:")
                for i, (ip, status) in enumerate(devices, 1):
                    print(f"{i}. {ip} ({status})")
                
                try:
                    index = int(input("\n选择设备编号: ")) - 1
                    if 0 <= index < len(devices):
                        return devices[index][0]
                    else:
                        print("❌ 无效的选择")
                except ValueError:
                    print("❌ 请输入数字")
        return None
    
    elif choice == "4":
        ip = input("请输入新的IP地址: ").strip()
        try:
            ipaddress.ip_address(ip)
            if update_board_ip_config(ip):
                return ip
        except ValueError:
            print("❌ 无效的IP地址格式")
    
    return None

def main():
    parser = argparse.ArgumentParser(description="D2智能安防系统网络配置助手")
    parser.add_argument("--ip", help="指定开发板IP地址")
    parser.add_argument("--scan", action="store_true", help="扫描网络寻找设备")
    parser.add_argument("--test", action="store_true", help="测试指定IP的连接")
    parser.add_argument("--interactive", action="store_true", help="交互式配置")
    
    args = parser.parse_args()
    
    print_banner()
    
    # 显示本机网络信息
    local_ip, network_base, netmask = get_local_network_info()
    
    if args.scan:
        if network_base:
            network_prefix = ".".join(network_base.split(".")[:-1])
            scan_network_range(network_prefix)
        else:
            print("❌ 无法获取本机网络信息")
        return
    
    if args.ip:
        board_ip = args.ip
    elif args.interactive:
        board_ip = interactive_ip_config()
        if not board_ip:
            print("❌ 配置取消")
            return
    else:
        board_ip = "192.168.1.100"  # 默认IP
    
    print(f"\n🎯 目标开发板IP: {board_ip}")
    
    if args.test or args.ip or args.interactive:
        # 测试连接
        ping_ok, tcp_ok = test_ip_connectivity(board_ip)
        print(f"   Ping测试: {'✅' if ping_ok else '❌'}")
        print(f"   TCP测试: {'✅' if tcp_ok else '❌'}")
        
        if tcp_ok:
            test_board_communication(board_ip)
    
    # 生成使用建议
    print("\n💡 使用建议:")
    print(f"   python3 face_recognition_client.py --ip {board_ip}")
    print(f"   python3 yolo_face_client.py --ip {board_ip}")
    print(f"   python3 tcp_test_client.py --ip {board_ip}")

if __name__ == "__main__":
    main()
