#!/bin/bash

echo "🔧 容器内网络路由配置 (临时方案)"
echo "================================="

echo ""
echo "📋 当前网络状态:"
echo "容器IP: $(hostname -I)"
echo "路由表:"
cat /proc/net/route

echo ""
echo "🧪 测试开发板连接:"

# 尝试直接连接
python3 -c "
import socket
import time

def test_connection(host, port, timeout=3):
    try:
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(timeout)
        result = sock.connect_ex((host, port))
        sock.close()
        return result == 0
    except Exception as e:
        print(f'连接异常: {e}')
        return False

print('测试连接到开发板...')
if test_connection('192.168.2.1', 8888):
    print('✅ 可以直接连接到开发板!')
    print('🎉 网络配置正常，无需调整')
else:
    print('❌ 无法连接到开发板')
    print('建议使用自定义网络重启容器')
"

echo ""
echo "📡 扫描网络中的设备:"

# 尝试扫描常见网段
python3 -c "
import socket
import subprocess
import threading
import time

def scan_ip(ip, port=8888, timeout=1):
    try:
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(timeout)
        result = sock.connect_ex((ip, port))
        sock.close()
        if result == 0:
            print(f'✅ 发现设备: {ip}:{port}')
            return True
    except:
        pass
    return False

print('扫描可能的开发板IP...')

# 扫描192.168.x.x网段
networks = [
    '192.168.1',
    '192.168.2', 
    '192.168.0',
    '10.0.0',
    '172.16.0'
]

found_devices = []
for net in networks:
    print(f'扫描 {net}.x 网段...')
    for i in range(1, 255):
        ip = f'{net}.{i}'
        if scan_ip(ip):
            found_devices.append(ip)

if found_devices:
    print(f'\\n🎯 发现的设备: {found_devices}')
    print('请更新config.py中的IP地址')
else:
    print('\\n❌ 未发现开发板设备')
    print('建议检查开发板是否启动并刷入固件')
"
