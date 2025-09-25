#!/usr/bin/env python3

import socket
import time
import subprocess

def ping_test(ip):
    """测试ping连通性"""
    try:
        result = subprocess.run(['ping', '-c', '3', ip], 
                              capture_output=True, text=True, timeout=10)
        if result.returncode == 0:
            print(f"✓ Ping {ip} 成功")
            return True
        else:
            print(f"✗ Ping {ip} 失败")
            return False
    except Exception as e:
        print(f"✗ Ping测试异常: {e}")
        return False

def port_scan(ip, ports):
    """扫描指定端口"""
    open_ports = []
    for port in ports:
        try:
            sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            sock.settimeout(2)
            result = sock.connect_ex((ip, port))
            if result == 0:
                open_ports.append(port)
                print(f"✓ 端口 {port} 开放")
            else:
                print(f"✗ 端口 {port} 关闭 (错误码: {result})")
            sock.close()
        except Exception as e:
            print(f"✗ 测试端口 {port} 异常: {e}")
    
    return open_ports

def main():
    board_ip = "192.168.10.19"
    target_port = 8888
    common_ports = [22, 23, 80, 443, 8080, 8888, 1883]
    
    print("=== 开发板网络诊断 ===")
    print(f"目标设备: {board_ip}")
    print()
    
    # 1. Ping测试
    print("1. 测试网络连通性...")
    if not ping_test(board_ip):
        print("网络不通，请检查：")
        print("- 开发板是否开机")
        print("- 网络连接是否正常")
        print("- IP地址是否正确")
        return
    
    print()
    
    # 2. 端口扫描
    print("2. 扫描常用端口...")
    open_ports = port_scan(board_ip, common_ports)
    
    print()
    
    # 3. 专门测试8888端口
    print("3. 详细测试8888端口...")
    for i in range(5):
        try:
            print(f"尝试 {i+1}/5...")
            sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            sock.settimeout(3)
            start_time = time.time()
            result = sock.connect_ex((board_ip, target_port))
            end_time = time.time()
            
            if result == 0:
                print(f"✓ 连接成功！耗时: {end_time-start_time:.2f}秒")
                sock.close()
                break
            else:
                print(f"✗ 连接失败，错误码: {result}, 耗时: {end_time-start_time:.2f}秒")
            
            sock.close()
            
        except Exception as e:
            print(f"✗ 连接异常: {e}")
        
        if i < 4:  # 不是最后一次
            time.sleep(2)
    
    print()
    
    # 4. 总结
    print("=== 诊断结果 ===")
    if target_port in open_ports:
        print(f"✓ 端口 {target_port} 可用，TCP服务器正在运行")
    else:
        print(f"✗ 端口 {target_port} 不可用，可能的原因：")
        print("- TCP服务器未启动")
        print("- 防火墙阻止了连接")
        print("- 开发板程序异常")
        print("- 端口被其他程序占用")
    
    if open_ports:
        print(f"发现开放端口: {open_ports}")
    else:
        print("未发现任何开放端口")

if __name__ == "__main__":
    main()
