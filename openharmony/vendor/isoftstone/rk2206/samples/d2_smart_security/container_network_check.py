#!/usr/bin/env python3
"""
Docker容器网络诊断工具
帮助诊断容器到开发板的网络连接问题
"""

import socket
import subprocess
import sys
import os

def run_command(cmd):
    """安全执行系统命令"""
    try:
        result = subprocess.run(cmd.split(), capture_output=True, text=True, timeout=10)
        return result.stdout.strip(), result.stderr.strip(), result.returncode
    except:
        return "", "命令执行失败", 1

def check_container_network():
    """检查容器网络配置"""
    print("🐳 Docker容器网络诊断")
    print("=" * 50)
    
    # 1. 检查容器IP
    try:
        with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as s:
            s.connect(("8.8.8.8", 80))
            container_ip = s.getsockname()[0]
            print(f"📍 容器IP地址: {container_ip}")
    except:
        print("❌ 无法获取容器IP地址")
    
    # 2. 检查网络接口
    print("\n🌐 网络接口信息:")
    stdout, stderr, code = run_command("cat /proc/net/dev")
    if code == 0:
        lines = stdout.split('\n')[2:]  # 跳过标题行
        for line in lines:
            if line.strip():
                interface = line.split(':')[0].strip()
                print(f"   接口: {interface}")
    
    # 3. 检查路由表
    print("\n🗺️  路由信息:")
    stdout, stderr, code = run_command("cat /proc/net/route")
    if code == 0:
        lines = stdout.split('\n')[1:]  # 跳过标题行
        for line in lines:
            if line.strip():
                parts = line.split()
                if len(parts) >= 8:
                    iface = parts[0]
                    dest = parts[1]
                    gateway = parts[2]
                    # 转换十六进制IP为可读格式
                    if dest == "00000000":
                        print(f"   默认路由: {iface} -> 网关")
                    else:
                        print(f"   路由: {iface}")
    
    # 4. 检查DNS
    print("\n🔍 DNS配置:")
    try:
        with open('/etc/resolv.conf', 'r') as f:
            dns_content = f.read()
            print(f"   {dns_content.strip()}")
    except:
        print("   无法读取DNS配置")

def test_network_connectivity():
    """测试网络连通性"""
    print("\n🔗 网络连通性测试:")
    
    # 测试目标
    targets = [
        ("8.8.8.8", 53, "Google DNS"),
        ("192.168.10.13", 6666, "目标TCP服务器"),  # 更新为新的服务器地址
    ]
    
    for ip, port, name in targets:
        print(f"\n   测试 {name} ({ip}:{port})...")
        try:
            sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            sock.settimeout(5)
            result = sock.connect_ex((ip, port))
            sock.close()
            
            if result == 0:
                print(f"   ✅ {name} 连接成功")
            else:
                print(f"   ❌ {name} 连接失败 (错误: {result})")
                
        except Exception as e:
            print(f"   ❌ {name} 测试异常: {e}")

def show_solutions():
    """显示解决方案"""
    print("\n💡 Docker容器网络问题解决方案:")
    print("-" * 40)
    
    print("方案1: 使用主机网络模式 (推荐)")
    print("   在宿主机上重启容器:")
    print("   docker run --network host -it <镜像名>")
    
    print("\n方案2: 配置端口映射")
    print("   docker run -p 8888:8888 -it <镜像名>")
    print("   (需要开发板支持)")
    
    print("\n方案3: 使用bridge网络并配置路由")
    print("   需要在宿主机上配置网络桥接")
    
    print("\n方案4: 检查开发板网络")
    print("   确保开发板和宿主机在同一网络")
    print("   确认开发板IP: 根据WiFi分配")
    print("   确认TCP客户端连接: 192.168.10.13:6666")
    print("   确认TCP服务端口: 8888")

def main():
    check_container_network()
    test_network_connectivity()
    show_solutions()
    
    print("\n" + "="*50)
    print("📋 总结:")
    print("如果看到开发板连接失败，这是正常的Docker网络隔离")
    print("请按照上述解决方案配置网络或重启容器")

if __name__ == "__main__":
    main()
