# D2智能安防系统 - 数据传输脚本使用指南

## 🎯 快速开始

### 第一步：开发板准备
1. **编译项目**: `python3 build.py d2_smart_security`
2. **烧录固件**: 将编译好的固件烧录到D2开发板
3. **网络连接**: 开发板会自动连接到"沐梵民宿"网络

### 第二步：选择合适的数据传输脚本

## 📱 主要数据传输脚本

### 1. **图像处理模拟器** (推荐)
```bash
python3 image_processing_simulator.py
```

**功能**: 
- 模拟摄像头AI系统
- 向开发板发送图像检测结果
- 触发智能报警响应

**支持的检测类型**:
- `FIRE:95:Fire detected` - 火灾检测 (高优先级)
- `SMOKE:80:Smoke alarm` - 烟雾检测 (高优先级)  
- `INTRUSION:90:Unknown person` - 入侵检测 (中优先级)
- `PERSON:85:Person detected` - 人员检测 (低优先级)
- `FACE:88:Known person` - 已知人脸 (无报警)
- `UNKNOWN:75:Stranger` - 陌生人 (中优先级)
- `CLEAR:100:All clear` - 清除报警

**使用示例**:
```
🎬 启动后选择模式:
1 - 交互模式 (手动输入命令)
2 - 自动模拟模式 (预设场景)

交互模式输入格式:
TYPE:CONFIDENCE:DESCRIPTION

示例命令:
FIRE:95:Fire detected in room 1
INTRUSION:90:Unauthorized entry
CLEAR:100:System normal
```

### 2. **简单连接测试器** (新增)
```bash
python3 simple_board_test.py
```

**功能**:
- 快速测试与开发板的连接
- 自动尝试常见IP地址
- 发送测试消息验证通信

### 3. **TCP客户端测试器**
```bash
python3 tcp_test_client.py
```

**功能**:
- 基础TCP通信测试
- 发送控制命令到开发板
- 端口: 8888 (控制端口)

### 4. **系统综合测试**
```bash
bash test_system.sh
```

**功能**:
- 一键测试所有系统功能
- 网络连接检查
- 服务状态验证

## 🔧 网络配置

### 开发板网络配置
- **WiFi**: 沐梵民宿_5G / MF123456
- **图像报警端口**: 9999
- **TCP客户端端口**: 6666 (连接外部服务器)
- **控制端口**: 8888

### PC端IP配置
脚本会自动尝试以下IP地址:
- `192.168.10.13:9999` (容器IP)
- `192.168.1.100:9999` (常见IP1)
- `192.168.0.100:9999` (常见IP2)  
- `192.168.2.1:9999` (静态IP)

## 🎮 实际使用流程

### 场景1: 测试图像AI检测功能
```bash
# 1. 启动图像处理模拟器
python3 image_processing_simulator.py

# 2. 选择交互模式 (输入1)
# 3. 发送测试命令:
FIRE:95:Fire detected in kitchen
# 预期: 开发板触发高优先级火灾报警

PERSON:85:Person in living room  
# 预期: 开发板触发低优先级人员检测

CLEAR:100:All systems normal
# 预期: 关闭所有报警
```

### 场景2: 验证系统连接
```bash
# 快速连接测试
python3 simple_board_test.py

# 如果连接失败，检查:
# 1. 开发板是否已启动
# 2. WiFi连接状态
# 3. IP地址是否正确
```

### 场景3: 模拟安防监控场景
```bash
# 启动自动模拟模式
python3 image_processing_simulator.py
# 选择模式 2 (自动模拟)
# 系统会自动播放一系列检测场景
```

## 📊 数据格式说明

### 发送到开发板的格式 (端口9999)
```
TYPE:CONFIDENCE:DESCRIPTION
```

**示例**:
- `FIRE:95:Fire detected in room 1`
- `SMOKE:80:Smoke alarm triggered`
- `INTRUSION:90:Unknown person at door`

### 开发板响应格式
```
STATUS:0,ACTION:3,MSG:Fire alarm triggered
```

**状态码**:
- 0: 成功处理
- 1: 格式错误
- 2: 置信度不足

**动作码**:
- 0: 无动作
- 1: 仅警示灯
- 2: 仅蜂鸣器
- 3: 蜂鸣器+警示灯

## ⚠️ 故障排除

### 连接失败
1. **检查开发板状态**: 确保程序已烧录并运行
2. **验证网络**: PC和开发板必须在同一网络
3. **确认IP**: 使用网络扫描工具找到正确IP
4. **端口检查**: 确认端口9999未被占用

### 无响应
1. **检查消息格式**: 确保符合`TYPE:CONFIDENCE:DESCRIPTION`格式
2. **置信度要求**: 大部分检测类型需要≥60%置信度
3. **服务状态**: 确认开发板图像报警服务正常运行

### 性能优化
1. **连接稳定性**: 使用有线连接或稳定WiFi
2. **消息频率**: 避免过于频繁发送消息
3. **网络延迟**: 预留足够的响应时间

## 📋 推荐使用顺序

1. **首次使用**: `python3 simple_board_test.py`
2. **功能测试**: `python3 image_processing_simulator.py` (交互模式)
3. **压力测试**: `python3 image_processing_simulator.py` (自动模式)
4. **综合验证**: `bash test_system.sh`

## 💡 高级用法

### 自定义IP地址
```python
# 修改脚本中的IP配置
simulator = ImageProcessingSimulator(board_ip='YOUR_BOARD_IP', board_port=9999)
```

### 批量测试
```bash
# 创建测试脚本批量发送命令
for i in {1..10}; do
    echo "PERSON:85:Test detection $i" | python3 -c "
import socket
s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
s.connect(('192.168.10.13', 9999))
s.send(input().encode())
print(s.recv(1024).decode())
s.close()
"
    sleep 2
done
```

---

## 🎉 完成！

现在您可以使用这些脚本与D2智能安防开发板进行数据传输了！

**最推荐使用**: `python3 image_processing_simulator.py` 来模拟摄像头AI检测数据传输。
