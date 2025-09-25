#!/bin/bash

# 人脸识别客户端依赖安装脚本

echo "正在安装人脸识别客户端依赖..."

# 更新pip
python3 -m pip install --upgrade pip

# 安装基础依赖
pip3 install opencv-python numpy

# 安装人脸识别库 (可选，推荐)
echo "安装 face_recognition 库 (推荐用于精确人脸识别)..."
pip3 install face_recognition

# 安装YOLO库 (可选)
echo "安装 ultralytics (YOLOv8) 库 (可选用于人体检测)..."
pip3 install ultralytics

echo "依赖安装完成！"
echo ""
echo "使用说明："
echo "1. 创建 known_faces 文件夹"
echo "2. 将目标人脸照片(.jpg格式)放入 known_faces 文件夹"
echo "3. 运行: python3 face_recognition_client.py --ip <开发板IP>"
echo ""
echo "注意：如果 face_recognition 安装失败，可以只使用 OpenCV 进行基础人脸检测"
