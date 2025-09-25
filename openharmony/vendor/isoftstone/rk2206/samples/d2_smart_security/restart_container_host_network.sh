#!/bin/bash

# Docker容器重启脚本 - 使用主机网络模式
# 这个脚本需要在宿主机上运行

echo "🐳 Docker容器重启脚本 - 主机网络模式"
echo "=" * 50

# 当前容器信息
CONTAINER_ID="fb8ae454fde2c5ac9db6204bc89f7b72502b9b092000d148a5aba597ccd57cea"
SHORT_ID="fb8ae454fde2"

echo "📋 当前容器信息:"
echo "   容器ID: $SHORT_ID"
echo "   完整ID: $CONTAINER_ID"

echo ""
echo "⚠️  注意: 此脚本需要在宿主机上运行，不是在容器内！"
echo ""

# 获取当前容器的镜像名和运行参数
echo "🔍 获取容器运行信息..."

# 查看容器详细信息的命令
echo "在宿主机上运行以下命令获取容器信息:"
echo ""
echo "# 1. 查看容器详细信息"
echo "docker inspect $SHORT_ID"
echo ""
echo "# 2. 查看容器使用的镜像"
echo "docker inspect $SHORT_ID | grep '\"Image\"' | head -1"
echo ""
echo "# 3. 查看容器挂载的卷"
echo "docker inspect $SHORT_ID | grep -A 10 '\"Mounts\"'"
echo ""

# 停止并重启容器的命令模板
echo "🚀 重启容器使用主机网络模式:"
echo ""
echo "# 停止当前容器"
echo "docker stop $SHORT_ID"
echo ""
echo "# 使用主机网络重启 (需要替换 <镜像名>)"
echo "docker run --network host -it \\"
echo "  -v /home/openharmony:/home/openharmony \\"
echo "  -w /home/openharmony \\"
echo "  <镜像名>"
echo ""

# 快速重启命令 (如果知道镜像名)
echo "💡 如果您知道镜像名，可以直接使用:"
echo ""
echo "# 方式1: 使用镜像名重启"
echo "docker run --network host -it -v /home/openharmony:/home/openharmony <镜像名>"
echo ""
echo "# 方式2: 基于当前容器创建新镜像并重启"
echo "docker commit $SHORT_ID my-openharmony-dev"
echo "docker run --network host -it -v /home/openharmony:/home/openharmony my-openharmony-dev"
echo ""

# 验证网络的命令
echo "✅ 重启后验证网络连接:"
echo ""
echo "# 在新容器中测试连接"
echo "cd /home/openharmony/vendor/isoftstone/rk2206/samples/d2_smart_security"
echo "python3 -c \"import socket; s=socket.socket(); print('✅ 连接成功' if s.connect_ex(('192.168.2.1', 8888))==0 else '❌ 连接失败'); s.close()\""
echo ""

# 启动人脸识别客户端
echo "🎯 启动人脸识别客户端:"
echo ""
echo "cd /home/openharmony/vendor/isoftstone/rk2206/samples/d2_smart_security"
echo "python3 face_recognition_client.py --ip 192.168.2.1"
echo ""

echo "📝 使用说明:"
echo "1. 退出当前容器 (Ctrl+D 或 exit)"
echo "2. 在宿主机上运行上述命令"
echo "3. 重新进入使用主机网络的容器"
echo "4. 测试连接并运行人脸识别程序"

echo ""
echo "🔧 如果遇到权限问题，在命令前加 sudo"
