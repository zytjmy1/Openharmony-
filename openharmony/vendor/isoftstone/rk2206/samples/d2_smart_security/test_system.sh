#!/bin/bash

# 快速测试脚本

echo "=== D2智能安防系统测试 ==="
echo ""

# 检查Python依赖
echo "1. 检查Python依赖..."
python3 -c "import cv2, numpy; print('OpenCV和NumPy已安装')" 2>/dev/null || echo "❌ OpenCV或NumPy未安装"

python3 -c "import face_recognition; print('face_recognition已安装')" 2>/dev/null || echo "⚠️ face_recognition未安装 (将使用OpenCV检测)"

python3 -c "import ultralytics; print('YOLO已安装')" 2>/dev/null || echo "⚠️ YOLO未安装 (可选)"

echo ""

# 检查摄像头
echo "2. 检查摄像头..."
if ls /dev/video* >/dev/null 2>&1; then
    echo "✅ 检测到摄像头设备: $(ls /dev/video*)"
else
    echo "❌ 未检测到摄像头设备"
fi

echo ""

# 检查已知人脸
echo "3. 检查已知人脸库..."
if [ -d "known_faces" ]; then
    face_count=$(ls known_faces/*.jpg 2>/dev/null | wc -l)
    if [ $face_count -gt 0 ]; then
        echo "✅ 找到 $face_count 张人脸图片"
        ls known_faces/*.jpg 2>/dev/null | sed 's/^/   - /'
    else
        echo "⚠️ known_faces目录为空，请添加目标人脸图片(.jpg格式)"
    fi
else
    echo "❌ known_faces目录不存在"
fi

echo ""

# 网络测试
echo "4. 网络连接测试..."
read -p "请输入开发板IP地址 (默认: 192.168.1.100): " board_ip
board_ip=${board_ip:-192.168.1.100}

echo "测试网络连通性..."
if ping -c 1 -W 2 $board_ip >/dev/null 2>&1; then
    echo "✅ 网络连通正常"
    
    echo "测试TCP端口8888..."
    if timeout 3 bash -c "echo >/dev/tcp/$board_ip/8888" 2>/dev/null; then
        echo "✅ TCP端口8888可访问"
    else
        echo "❌ TCP端口8888无法访问，请检查开发板程序是否运行"
    fi
else
    echo "❌ 无法连接到开发板 $board_ip"
fi

echo ""

# 提供测试选项
echo "5. 测试选项:"
echo "   a) 测试TCP通信: python3 tcp_test_client.py $board_ip"
echo "   b) 运行人脸识别: python3 face_recognition_client.py --ip $board_ip"
echo "   c) 安装依赖: ./install_deps.sh"
echo ""

read -p "是否现在运行TCP测试? (y/n): " run_test
if [ "$run_test" = "y" ] || [ "$run_test" = "Y" ]; then
    echo "启动TCP测试客户端..."
    python3 tcp_test_client.py $board_ip
fi
