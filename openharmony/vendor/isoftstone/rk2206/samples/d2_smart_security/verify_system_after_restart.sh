#!/bin/bash

# 容器重启后的系统验证脚本
# 在新的主机网络容器中运行此脚本

echo "🔍 D2智能安防系统 - 重启后验证"
echo "=================================="

# 检查当前网络配置
echo ""
echo "📶 网络配置检查:"
echo "----------------"
echo "容器IP地址:"
hostname -I

echo ""
echo "网络接口:"
if command -v ip &> /dev/null; then
    ip addr show | grep -E "inet|docker|eth"
else
    ifconfig | grep -E "inet|docker|eth"
fi

echo ""
echo "路由表:"
if command -v ip &> /dev/null; then
    ip route | head -5
else
    route -n | head -5
fi

# 检查Python环境
echo ""
echo "🐍 Python环境检查:"
echo "------------------"
python3 --version
echo "Python路径: $(which python3)"

# 检查必要的库
echo ""
echo "📚 依赖库检查:"
echo "--------------"
python3 -c "
import sys
required_packages = ['cv2', 'face_recognition', 'numpy', 'socket']
missing_packages = []

for package in required_packages:
    try:
        __import__(package)
        print(f'✅ {package} - 已安装')
    except ImportError:
        print(f'❌ {package} - 未安装')
        missing_packages.append(package)

if missing_packages:
    print(f'\\n⚠️  缺失的包: {missing_packages}')
    print('请运行: bash install_deps.sh')
else:
    print('\\n✅ 所有必要的Python包已安装')
"

# 测试开发板连接
echo ""
echo "🔌 开发板连接测试:"
echo "------------------"
echo "目标: 192.168.10.13:6666"

python3 -c "
import socket
import time

def test_connection(host, port, timeout=5):
    try:
        sock = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        sock.settimeout(timeout)
        result = sock.connect_ex((host, port))
        sock.close()
        return result == 0
    except Exception as e:
        print(f'连接异常: {e}')
        return False

# 测试连接
host = '192.168.10.13'
port = 6666

print(f'正在测试连接到 {host}:{port}...')
if test_connection(host, port):
    print('✅ 成功连接到开发板!')
    print('📡 TCP服务器响应正常')
else:
    print('❌ 无法连接到开发板')
    print('🔧 请检查:')
    print('   1. 开发板是否已启动并刷入固件')
    print('   2. IP地址是否正确 (192.168.10.13)')
    print('   3. 网络是否连通')
    print('   4. 容器是否使用主机网络模式')
"

# 检查项目文件
echo ""
echo "📁 项目文件检查:"
echo "---------------"
project_dir="/home/openharmony/vendor/isoftstone/rk2206/samples/d2_smart_security"
cd "$project_dir"

files_to_check=(
    "face_recognition_client.py"
    "yolo_face_client.py"
    "tcp_test_client.py"
    "known_faces/"
    "README_FaceRecognition.md"
)

for file in "${files_to_check[@]}"; do
    if [ -e "$file" ]; then
        echo "✅ $file"
    else
        echo "❌ $file - 缺失"
    fi
done

# 检查known_faces目录
echo ""
echo "👤 目标人脸图片:"
echo "---------------"
known_faces_dir="$project_dir/known_faces"
if [ -d "$known_faces_dir" ]; then
    face_count=$(find "$known_faces_dir" -name "*.jpg" -o -name "*.png" -o -name "*.jpeg" | wc -l)
    if [ "$face_count" -gt 0 ]; then
        echo "✅ 发现 $face_count 张目标人脸图片"
        find "$known_faces_dir" -name "*.jpg" -o -name "*.png" -o -name "*.jpeg" | head -5
    else
        echo "⚠️  known_faces目录为空"
        echo "请添加目标人脸图片到该目录"
    fi
else
    echo "❌ known_faces目录不存在"
fi

# 摄像头检查
echo ""
echo "📷 摄像头设备检查:"
echo "-----------------"
if [ -e "/dev/video0" ]; then
    echo "✅ 发现摄像头设备: /dev/video0"
    # 检查摄像头权限
    if [ -r "/dev/video0" ]; then
        echo "✅ 摄像头权限正常"
    else
        echo "⚠️  摄像头权限不足，可能需要 sudo 权限"
    fi
else
    echo "⚠️  未发现摄像头设备"
    echo "请检查摄像头连接或Docker容器设备挂载"
fi

echo ""
echo "🎯 下一步操作:"
echo "=============="
echo "如果所有检查都通过，您可以:"
echo ""
echo "1. 添加目标人脸图片:"
echo "   cp /path/to/face.jpg known_faces/"
echo ""
echo "2. 启动人脸识别客户端:"
echo "   python3 face_recognition_client.py --ip 192.168.10.13"
echo ""
echo "3. 或使用YOLO增强版本:"
echo "   python3 yolo_face_client.py --ip 192.168.10.13"
echo ""
echo "4. 测试TCP通信:"
echo "   python3 tcp_test_client.py 192.168.10.13 8888"

echo ""
echo "✅ 验证完成!"
