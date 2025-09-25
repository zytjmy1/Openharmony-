#!/bin/bash
# 安装人脸检测安防系统的依赖

echo "正在安装人脸检测安防系统依赖..."

# 更新系统包
sudo apt update

# 安装Python和pip
sudo apt install -y python3 python3-pip

# 安装OpenCV依赖
sudo apt install -y libopencv-dev python3-opencv

# 安装Python包
pip3 install --upgrade pip
pip3 install ultralytics
pip3 install opencv-python
pip3 install numpy
pip3 install Pillow

# 验证安装
echo "验证安装..."
python3 -c "import cv2; print('OpenCV版本:', cv2.__version__)"
python3 -c "import ultralytics; print('Ultralytics安装成功')"

echo "依赖安装完成！"
echo ""
echo "使用方法："
echo "1. 连接USB摄像头"
echo "2. 确保开发板在同一网络中(IP: 192.168.10.21)"
echo "3. 运行: python3 /home/face_detection_security.py"
