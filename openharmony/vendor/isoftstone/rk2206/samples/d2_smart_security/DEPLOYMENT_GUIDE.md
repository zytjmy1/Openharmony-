# D2智能安防系统 - 部署指南

## 🎯 部署流程概览

### 1. 编译完成状态 ✅
- 代码编译成功，无错误
- 蜂鸣器已默认禁用 (`BEEP_ENABLED false`)
- 开发板IP地址设置为: `192.168.1.100`
- TCP服务器端口: `8888`

### 2. 固件烧录 🔧

```bash
# 进入工具目录
cd /home/openharmony

# 使用烧录工具将固件写入开发板
# 固件位置: out/rk2206/isoftstone-rk2206/

# 使用flash.py工具烧录
python3 flash.py --board rk2206
```

### 3. 网络配置 🌐

#### 方法一：修改路由器DHCP设置
- 将开发板MAC地址绑定到 192.168.1.100
- 确保PC与开发板在同一网段

#### 方法二：修改PC网络设置
```bash
# 设置PC网络适配器为静态IP
# IP: 192.168.1.50
# 子网掩码: 255.255.255.0
# 网关: 192.168.1.1
```

#### 方法三：修改固件中的IP地址
编辑 `/home/openharmony/vendor/isoftstone/rk2206/samples/d2_smart_security/include/system_config.h`:
```c
#define BOARD_STATIC_IP "你的目标IP"    // 修改为你的网段IP
```
然后重新编译并烧录。

### 4. Python环境准备 🐍

```bash
cd /home/openharmony/vendor/isoftstone/rk2206/samples/d2_smart_security

# 安装Python依赖
chmod +x install_deps.sh
./install_deps.sh

# 创建已知人脸目录
mkdir -p known_faces

# 添加目标人脸照片 (JPG格式)
# 将人脸照片复制到 known_faces/ 目录
# 例如: cp /path/to/your/face.jpg known_faces/john.jpg
```

### 5. 系统测试 🧪

#### 测试网络连接
```bash
# 测试开发板连接
python3 tcp_test_client.py --ip 192.168.1.100 --test-connection

# 测试基本TCP通信
python3 tcp_test_client.py --ip 192.168.1.100 --test-alarm
```

#### 测试人脸识别
```bash
# 基础人脸识别测试 (自动检测开发板)
python3 face_recognition_client.py

# 指定开发板IP运行
python3 face_recognition_client.py --ip 192.168.1.100

# 使用YOLO增强模式
python3 yolo_face_client.py --ip 192.168.1.100

# 无显示模式 (适合服务器运行)
python3 face_recognition_client.py --ip 192.168.1.100 --no-preview
```

#### 系统完整测试
```bash
# 运行完整系统测试
chmod +x test_system.sh
./test_system.sh
```

### 6. 运行模式说明 📋

#### 控制按键说明
- **'q'**: 退出程序
- **'s'**: 手动发送测试报警
- **'+'**: 提高检测置信度阈值
- **'-'**: 降低检测置信度阈值

#### 系统状态指示
- **绿色**: 检测到已知人脸 (安全)
- **红色**: 检测到陌生人脸 (报警)
- **白色**: 无人脸检测

### 7. 故障排除 🔧

#### 网络连接问题
```bash
# 检查开发板IP
ping 192.168.1.100

# 检查端口连通性
telnet 192.168.1.100 8888

# 扫描网络中的开发板
python3 face_recognition_client.py --scan
```

#### 摄像头问题
```bash
# 测试摄像头 (Linux)
ls /dev/video*

# 测试不同摄像头索引
python3 face_recognition_client.py --camera 1
python3 face_recognition_client.py --camera 2
```

#### 人脸识别准确性问题
1. 确保 `known_faces/` 目录中有清晰的人脸照片
2. 照片应包含正面人脸，光照良好
3. 调整检测置信度阈值 (运行时按 '+' 或 '-')
4. 尝试使用YOLO模式获得更好的检测效果

### 8. 系统配置文件位置 📁

#### 开发板配置
- `/home/openharmony/vendor/isoftstone/rk2206/samples/d2_smart_security/include/system_config.h`
  - 网络设置
  - 硬件控制开关
  - 调试模式设置

#### Python客户端配置
- `face_recognition_client.py`: 主要人脸识别客户端
- `yolo_face_client.py`: YOLO增强版客户端
- `tcp_test_client.py`: TCP通信测试工具

### 9. 生产部署建议 🚀

#### 服务器运行模式
```bash
# 后台运行人脸识别服务
nohup python3 face_recognition_client.py --ip 192.168.1.100 --no-preview > face_recognition.log 2>&1 &

# 检查运行状态
ps aux | grep face_recognition
tail -f face_recognition.log
```

#### 系统服务配置
创建 systemd 服务文件实现开机自启:
```bash
sudo nano /etc/systemd/system/d2-security.service
```

#### 安全建议
1. 定期更新已知人脸库
2. 监控系统日志
3. 设置合适的报警冷却时间
4. 考虑添加时间段控制功能

### 10. 技术支持 📞

如有问题，请检查:
1. `README_FaceRecognition.md` - 详细技术说明
2. 系统日志输出
3. 网络连接状态
4. 硬件连接情况

---

## 🔧 快速启动命令

```bash
# 1. 编译 (已完成)
cd /home/openharmony && hb build -f

# 2. 烧录固件
python3 flash.py --board rk2206

# 3. 安装依赖
cd vendor/isoftstone/rk2206/samples/d2_smart_security
./install_deps.sh

# 4. 添加人脸照片
cp your_face.jpg known_faces/

# 5. 启动系统
python3 face_recognition_client.py --ip 192.168.1.100
```

**注意**: 系统已配置蜂鸣器默认禁用，避免噪音干扰。如需启用声音，请修改 `system_config.h` 中的 `BEEP_ENABLED` 为 `true` 并重新编译。
