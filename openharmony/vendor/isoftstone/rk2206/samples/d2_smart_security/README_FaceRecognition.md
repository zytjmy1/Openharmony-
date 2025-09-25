# D2智能安防系统 - 人脸识别功能使用说明

## 系统概述

本系统结合了硬件安防设备和人工智能人脸识别技术，当检测到陌生人脸时，会自动向开发板发送报警信号，触发蜂鸣器、警示灯等安防设备。

## 系统架构

```
[摄像头] -> [人脸识别客户端] -> [TCP通信] -> [开发板] -> [报警设备]
```

## 功能特性

1. **多种人脸检测方案**:
   - 优先使用 `face_recognition` 库进行精确人脸识别
   - 备用方案使用 OpenCV 进行基础人脸检测
   - 可选使用 YOLO 进行人体检测

2. **TCP通信协议**:
   - 与开发板建立TCP连接 (默认端口8888)
   - 发送标准化命令格式
   - 支持实时状态查询和控制

3. **安防功能**:
   - 实时监控摄像头画面
   - 与预设人脸库比对
   - 检测到陌生人自动报警
   - 支持手动测试功能

## 安装步骤

### 1. 安装Python依赖

```bash
cd /home/openharmony/vendor/isoftstone/rk2206/samples/d2_smart_security/
./install_deps.sh
```

### 2. 准备人脸库

```bash
# 创建已知人脸目录
mkdir known_faces

# 将目标人脸照片放入目录 (JPG格式)
# 文件名将作为人脸标识
cp your_face.jpg known_faces/
cp family_member.jpg known_faces/
```

### 3. 编译开发板程序

```bash
cd /home/openharmony
hb build -f
```

### 4. 烧录程序到开发板

按照开发板说明烧录编译好的程序。

## 使用方法

### 方法一：人脸识别客户端

```bash

cd vendor/isoftstone/rk2206/samples/d2_smart_security
# 基本使用 (自动检测开发板IP)
python3 face_recognition_client.py

# 指定开发板IP
python3 face_recognition_client.py --ip 192.168.1.100

# 指定摄像头和端口
python3 face_recognition_client.py --ip 192.168.1.100 --port 8888 --camera 0

# 不显示预览窗口 (适合无头运行)
python3 face_recognition_client.py --ip 192.168.1.100 --no-preview
```

**操作说明**：
- 程序启动后会显示摄像头画面
- 绿色文字表示安全状态
- 红色文字表示检测到陌生人，已发送报警
- 按 `q` 退出程序
- 按 `s` 手动发送测试报警

### 方法二：TCP测试客户端

```bash
# 连接并测试TCP通信
python3 tcp_test_client.py 192.168.1.100

# 指定端口
python3 tcp_test_client.py 192.168.1.100 8888
```

## TCP命令协议

| 命令类型 | 值 | 说明 | 参数1 | 参数2 |
|---------|---|------|-------|-------|
| GET_STATUS | 1 | 获取安防状态 | - | - |
| SET_ALARM | 2 | 设置报警状态 | 0=关闭, 1=开启 | - |
| SET_AUTO | 3 | 设置自动模式 | 0=关闭, 1=开启 | - |
| BEEP_CONTROL | 4 | 蜂鸣器控制 | 0=关闭, 1=开启 | - |
| LIGHT_CONTROL | 5 | 警示灯控制 | 0=关闭, 1=开启 | - |
| GET_SENSOR | 6 | 获取传感器数据 | - | - |
| HEARTBEAT | 7 | 心跳包 | - | - |

## 网络配置

### 1. 确认开发板IP地址

在开发板串口终端中输入：
```
ifconfig
```

### 2. 确认PC与开发板在同一网络

```bash
# 测试连通性
ping <开发板IP>

# 测试TCP端口
telnet <开发板IP> 8888
```

### 3. 配置防火墙 (如需要)

```bash
# Ubuntu/Debian
sudo ufw allow 8888

# CentOS/RHEL
sudo firewall-cmd --add-port=8888/tcp --permanent
```

## 故障排除

### 1. 连接失败

- 检查开发板IP地址是否正确
- 确认PC和开发板在同一网络
- 检查开发板TCP服务是否启动
- 检查防火墙设置

### 2. 摄像头无法打开

```bash
# 查看可用摄像头
ls /dev/video*

# 测试摄像头
python3 -c "import cv2; cap=cv2.VideoCapture(0); print('Camera OK' if cap.isOpened() else 'Camera Failed')"
```

### 3. 人脸识别库安装失败

如果 `face_recognition` 安装失败，可以使用OpenCV基础检测：

```bash
# 仅安装OpenCV
pip3 install opencv-python

# 运行时会自动降级到OpenCV检测
python3 face_recognition_client.py --ip <开发板IP>
```

### 4. 开发板程序问题

查看开发板串口输出，确认：
- TCP服务是否正常启动
- 端口8888是否监听
- 是否有错误信息

## 扩展功能

### 1. 添加更多人脸

```bash
# 直接添加JPG图片到known_faces目录
cp new_person.jpg known_faces/
```

### 2. 调整检测灵敏度

修改 `face_recognition_client.py` 中的参数：
- `alarm_cooldown`: 报警冷却时间
- 置信度阈值
- 人脸匹配阈值

### 3. 集成其他AI模型

可以替换或添加其他人工智能模型：
- YOLOv8人体检测
- 年龄性别识别
- 情绪识别
- 行为分析

## 开发板程序说明

开发板端的TCP服务器会：
1. 监听8888端口
2. 接收TCP命令
3. 控制硬件设备 (蜂鸣器、LED、传感器)
4. 返回状态信息

核心文件：
- `tcp_server.h/c`: TCP服务器实现
- `smart_security.c`: 硬件控制逻辑
- `iot.c`: 物联网云端通信

## 技术支持

如有问题，请检查：
1. 网络连接状态
2. 摄像头权限
3. Python依赖安装
4. 开发板程序状态
5. 串口输出信息
