#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
开发板IP地址扫描工具
扫描本地网络中监听8888端口的设备，找到开发板
"""

import socket
import threading
import ipaddress
import time
import subprocess
import sys
from concurrent.futures import ThreadPoolExecutor, as_completed

class BoardIPFinder:
    def __init__(self, port=8888, timeout=3):
        self.port = port
        self.timeout = timeout
        self.found_devices = []
        
    def get_local_networks(self):
        """获取本地网络段"""
        networks = []
        try:
            # 获取本机IP配置
            result = subprocess.run(['ip', 'route'], capture_output=True, text=True)
            for line in result.stdout.split('\n'):
                if 'src' in line and ('192.168.' in line or '10.' in line or '172.' in line):
                    parts = line.split()
                    for i, part in enumerate(parts):
                        if '/' in part and any(part.startswith(prefix) for prefix in ['192.168.', '10.', '172.']):
                            networks.append(part)
                            break
        except:
            # 备用方案：常见的内网网段
            networks = ['192.168.1.0/24', '192.168.0.0/24', '10.0.0.0/24']
            
        return networks
    
    def test_connection(self, ip):
        """测试单个IP的连接"""
        try:
            sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            sock.settimeout(self.timeout)
            result = sock.connect_ex((str(ip), self.port))
            sock.close()
            
            if result == 0:
                # 尝试发送测试命令确认是否为我们的开发板
                if self.test_board_response(str(ip)):
                    return str(ip)
        except:
            pass
        return None
    
    def test_board_response(self, ip):
        """测试是否为我们的开发板（发送心跳包）"""
        try:
            sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            sock.settimeout(2)
            sock.connect((ip, self.port))
            
            # 发送心跳包命令 (cmd_type=7)
            import struct
            command_data = struct.pack('BBBB', 7, 0, 0, 0)  # HEARTBEAT命令
            command_data += b'PING' + b'\x00' * 60  # 填充到64字节
            
            sock.send(command_data)
            response = sock.recv(1024)
            sock.close()
            
            # 如果有响应，认为是我们的开发板
            return len(response) > 0
        except:
            return False
    
    def scan_network(self, network):
        """扫描网络段"""
        print(f"扫描网络段: {network}")
        found_ips = []
        
        try:
            network_obj = ipaddress.IPv4Network(network, strict=False)
            # 限制扫描范围，避免扫描太多IP
            ips = list(network_obj.hosts())[:254]
            
            with ThreadPoolExecutor(max_workers=50) as executor:
                future_to_ip = {executor.submit(self.test_connection, ip): ip for ip in ips}
                
                for future in as_completed(future_to_ip):
                    result = future.result()
                    if result:
                        found_ips.append(result)
                        print(f"找到开发板: {result}:{self.port}")
                        
        except Exception as e:
            print(f"扫描网络 {network} 失败: {e}")
            
        return found_ips
    
    def find_boards(self):
        """查找所有开发板"""
        print(f"正在搜索监听端口 {self.port} 的开发板...")
        print("这可能需要几分钟时间，请耐心等待...\n")
        
        networks = self.get_local_networks()
        if not networks:
            print("未找到本地网络，使用默认网段")
            networks = ['192.168.1.0/24', '192.168.0.0/24']
        
        all_found = []
        for network in networks:
            found = self.scan_network(network)
            all_found.extend(found)
        
        return list(set(all_found))  # 去重

def main():
    print("=== D2智能安防开发板IP扫描工具 ===\n")
    
    finder = BoardIPFinder()
    
    # 首先尝试常见IP
    common_ips = [
        "192.168.1.100", "192.168.1.200", "192.168.1.10",
        "192.168.0.100", "192.168.0.200", "192.168.0.10",
        "10.0.0.100", "10.0.0.10"
    ]
    
    print("1. 先检查常见IP地址...")
    found_common = []
    for ip in common_ips:
        print(f"测试 {ip}:{finder.port}...", end="")
        if finder.test_connection(ip):
            found_common.append(ip)
            print(" ✓ 找到!")
        else:
            print(" ✗")
    
    if found_common:
        print(f"\n在常见IP中找到开发板:")
        for ip in found_common:
            print(f"  - {ip}:{finder.port}")
    else:
        print("\n在常见IP中未找到开发板")
        
        print("\n2. 开始全网段扫描...")
        found_boards = finder.find_boards()
        
        if found_boards:
            print(f"\n找到 {len(found_boards)} 个开发板:")
            for ip in found_boards:
                print(f"  - {ip}:{finder.port}")
        else:
            print("\n未找到任何开发板!")
            print("\n请检查:")
            print("1. 开发板是否已烧录程序并正常运行")
            print("2. 开发板是否连接到网络")
            print("3. PC和开发板是否在同一网络")
            print("4. 开发板的TCP服务是否启动在8888端口")
            return
    
    # 合并结果
    all_found = list(set(found_common + (found_boards if 'found_boards' in locals() else [])))
    
    if all_found:
        print(f"\n=== 扫描完成 ===")
        print(f"找到的开发板IP地址:")
        for i, ip in enumerate(all_found, 1):
            print(f"{i}. {ip}")
        
        print(f"\n您可以使用以下命令连接:")
        print(f"python3 face_recognition_client.py --ip {all_found[0]}")
        print(f"python3 tcp_test_client.py {all_found[0]}")

if __name__ == "__main__":
    main()
