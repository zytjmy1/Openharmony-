# 🐳 Docker容器环境下连接开发板指南

## 📋 当前状态
- **容器IP**: 172.17.0.2 (Docker默认网段)
- **开发板IP**: 192.168.2.1 (WiFi网段)
- **问题**: 容器和开发板在不同网段，无法直接通信

## 🚫 为什么连接失败？

Docker容器默认使用隔离网络，容器内的应用无法直接访问宿主机所在的局域网设备。

```
[Docker容器 172.17.0.2] ❌ [开发板 192.168.2.1]
```

## ✅ 解决方案

### 方案1：使用主机网络模式 (推荐)

在**宿主机**上重新启动容器，使用主机网络：

```bash
# 停止当前容器
docker stop <container_id>

# 使用主机网络重启
docker run --network host -it <镜像名>
```

这样容器就能直接访问宿主机网络中的设备。

### 方案2：使用端口转发 (如果开发板支持)

```bash
# 启动容器时映射端口
docker run -p 8888:8888 -it <镜像名>
```

### 方案3：配置自定义网络桥接

```bash
# 创建自定义网络
docker network create --driver bridge my-network

# 使用自定义网络启动容器
docker run --network my-network -it <镜像名>
```

## 🔧 在当前容器中的临时测试方法

虽然无法直接连接，但您可以：

### 1. 测试Python环境
```bash
cd /home/openharmony/vendor/isoftstone/rk2206/samples/d2_smart_security

# 检查Python依赖
python3 -c "import cv2, numpy; print('基础依赖OK')"

# 检查人脸识别库
python3 -c "import face_recognition; print('face_recognition OK')" 2>/dev/null || echo "face_recognition 需要安装"

# 检查YOLO库
python3 -c "from ultralytics import YOLO; print('YOLO OK')" 2>/dev/null || echo "YOLO 需要安装"
```

### 2. 准备人脸库
```bash
# 创建人脸目录
mkdir -p known_faces

# 这里需要您添加目标人脸照片
echo "请将目标人脸照片(JPG格式)放入 known_faces/ 目录"
```

### 3. 验证脚本语法
```bash
# 验证主要脚本语法
python3 -m py_compile face_recognition_client.py
python3 -m py_compile tcp_test_client.py
python3 -m py_compile yolo_face_client.py

echo "脚本语法验证完成"
```

## 📱 使用建议

### 最佳实践：
1. **退出当前容器**，在宿主机上使用 `--network host` 重启
2. 确保宿主机和开发板在同一WiFi网络
3. 使用 `python3 face_recognition_client.py --ip 192.168.2.1` 连接

### 备用方案：
如果无法重启容器，可以：
1. 在宿主机上直接运行Python脚本
2. 使用SSH端口转发
3. 配置Docker网络路由

## 🎯 验证开发板状态

从您的开发板日志可以看到：
```
[TCP Server] Server running, simulated clients: 1
[TCP Server] Status broadcast: smoke=1159.56, body=0, accel=0.12, beep=1, light=1, auto=1
```

✅ TCP服务器正在运行
✅ 开发板IP: 192.168.2.1
✅ 服务端口: 8888
✅ 系统状态正常

## 📞 下一步操作

1. **在宿主机上** 重启容器使用主机网络
2. 或者在宿主机上直接运行Python脚本
3. 验证网络连通性后启动人脸识别

## 🐛 故障排除

如果重启容器后仍无法连接：
1. 检查宿主机防火墙设置
2. 确认宿主机和开发板在同一网络
3. 使用 `ping 192.168.2.1` 测试连通性
4. 使用 `telnet 192.168.2.1 8888` 测试端口

---

**记住**: Docker容器的网络隔离是设计如此，需要明确配置才能访问外部网络设备！
