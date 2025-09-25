# 🐳 Docker容器重启指南 - 主机网络模式

## 📋 当前状态
- 容器ID: `fb8ae454fde2`
- 当前网络: 桥接模式 (172.17.0.2)
- 目标网络: 主机网络模式
- 开发板IP: `192.168.2.1:8888`

## 🚀 步骤1: 退出当前容器

在当前终端中输入以下命令之一退出容器：
```bash
exit
# 或者按 Ctrl+D
```

## 🔍 步骤2: 在宿主机上查看容器信息

退出容器后，在宿主机终端运行：

```bash
# 查看当前容器的镜像名
docker inspect fb8ae454fde2 | grep '"Image"' | head -1

# 查看容器的完整配置
docker inspect fb8ae454fde2 | grep -E '"Image"|"Mounts"' -A 5
```

## 🛠️ 步骤3: 重启容器使用主机网络

### 方法1: 使用原镜像重启 (推荐)
```bash
# 停止当前容器
docker stop fb8ae454fde2

# 查看镜像名后替换 <IMAGE_NAME>
docker run --network host -it \
  -v /home/openharmony:/home/openharmony \
  -w /home/openharmony \
  <IMAGE_NAME>
```

### 方法2: 创建新镜像重启
```bash
# 停止当前容器
docker stop fb8ae454fde2

# 基于当前容器创建新镜像
docker commit fb8ae454fde2 openharmony-face-recognition

# 使用新镜像启动容器
docker run --network host -it \
  -v /home/openharmony:/home/openharmony \
  -w /home/openharmony \
  openharmony-face-recognition
```

## ✅ 步骤4: 验证网络连接

重新进入容器后，运行以下命令验证网络：

```bash
# 切换到项目目录
cd /home/openharmony/vendor/isoftstone/rk2206/samples/d2_smart_security

# 测试网络连接
python3 docker_network_test.py

# 测试TCP连接
python3 -c "
import socket
try:
    s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
    result = s.connect_ex(('192.168.2.1', 8888))
    if result == 0:
        print('✅ 成功连接到开发板 192.168.2.1:8888')
    else:
        print('❌ 无法连接到开发板 192.168.2.1:8888')
    s.close()
except Exception as e:
    print(f'❌ 连接测试失败: {e}')
"
```

## 🎯 步骤5: 启动人脸识别系统

网络连接正常后，启动人脸识别客户端：

```bash
# 确保在项目目录
cd /home/openharmony/vendor/isoftstone/rk2206/samples/d2_smart_security

# 安装依赖 (如果需要)
bash install_deps.sh

# 添加目标人脸图片到 known_faces/ 目录
# 例如: cp /path/to/your/face.jpg known_faces/

# 启动人脸识别客户端
python3 face_recognition_client.py --ip 192.168.2.1 --port 8888

# 或使用YOLO增强版本
python3 yolo_face_client.py --ip 192.168.2.1 --port 8888
```

## 📝 常见问题解决

### 1. 权限问题
如果遇到权限问题，在Docker命令前加 `sudo`：
```bash
sudo docker stop fb8ae454fde2
sudo docker run --network host -it ...
```

### 2. 端口冲突
如果8888端口被占用，可以修改开发板配置或使用其他端口。

### 3. 网络连接失败
- 确保开发板已刷入最新固件
- 确认开发板IP地址是否为 192.168.2.1
- 检查宿主机和开发板是否在同一网络

### 4. Python依赖问题
```bash
# 在新容器中重新安装依赖
cd /home/openharmony/vendor/isoftstone/rk2206/samples/d2_smart_security
bash install_deps.sh
```

## 🎉 完成

重启完成后，您将拥有：
- ✅ 主机网络模式的Docker容器
- ✅ 直接访问开发板 192.168.2.1:8888 的能力
- ✅ 完整的人脸识别安全系统
- ✅ 可配置的硬件控制 (蜂鸣器默认关闭)

现在可以开始测试完整的人脸识别→TCP通信→开发板报警工作流程！
