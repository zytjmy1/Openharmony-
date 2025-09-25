# D2智能安防系统 - TCP图像识别报警使用指南

## 🎯 系统架构

```
[主机 192.168.10.13:6666] <--TCP连接--> [D2开发板TCP客户端] --> [图像报警系统]
```

## 📋 使用流程

### 1. 开发板端准备
```bash
# 1. 编译项目
cd /home/openharmony
hb build -f

# 2. 烧录到开发板
# 3. 开发板会自动连接WiFi: "沐梵民宿" / "MF123456"
# 4. 开发板会尝试连接到 192.168.10.13:6666
```

### 2. 主机端启动服务器
```bash
cd /home/openharmony/vendor/isoftstone/rk2206/samples/d2_smart_security
python3 host_tcp_server.py
```

### 3. 发送图像识别结果

#### 交互式模式示例：
```
> FIRE:95:Fire detected in kitchen
> SMOKE:80:Smoke alarm triggered
> INTRUSION:90:Unknown person detected
> PERSON:85:Person in living room
> CLEAR:100:All systems normal
```

#### 数据格式：
```
TYPE:CONFIDENCE:DESCRIPTION
```

## 🔥 支持的检测类型

| 类型 | 说明 | 置信度要求 | 报警级别 |
|------|------|------------|----------|
| FIRE | 火灾检测 | ≥60% | 高优先级 |
| SMOKE | 烟雾检测 | ≥60% | 高优先级 |
| INTRUSION | 入侵检测 | ≥60% | 中优先级 |
| UNKNOWN | 未知人员 | ≥60% | 中优先级 |
| PERSON | 普通人员 | ≥60% | 低优先级 |
| CLEAR | 清除报警 | 任意 | 无 |

## 🚨 报警响应

- **高优先级**: 蜂鸣器 + 警示灯闪烁
- **中优先级**: 蜂鸣器 + 警示灯闪烁  
- **低优先级**: 仅警示灯提示
- **清除**: 关闭所有报警

## ⚙️ 配置说明

### 开发板配置 (system_config.h)
```c
#define OC_SERVER_IP "192.168.10.13"   // 主机IP地址
#define OC_SERVER_PORT 6666            // 主机端口
#define WIFI_SSID "沐梵民宿"         // WiFi名称  
#define WIFI_PASSWORD "MF123456"       // WiFi密码
```

### 主机端配置
- IP地址: 192.168.10.13
- 端口: 6666
- 协议: TCP

## 🔧 故障排除

### 开发板无法连接主机
1. 确认主机IP地址为 192.168.10.13
2. 确认主机端服务器已启动在端口6666
3. 检查网络连通性
4. 确认开发板已连接到正确的WiFi网络

### 图像报警无响应
1. 检查置信度是否 ≥60%
2. 确认数据格式正确: TYPE:CONFIDENCE:DESCRIPTION
3. 查看开发板串口输出日志

### 网络连接测试
```bash
# 在主机上测试端口监听
netstat -ln | grep 6666

# 测试网络连通性
ping 192.168.10.13
```

## 📱 示例使用场景

### 场景1: 火灾报警
```
主机发送: FIRE:95:Fire detected in room 1
开发板响应: ACK:Result received
开发板动作: 蜂鸣器响起 + 红色警示灯闪烁
```

### 场景2: 入侵检测
```
主机发送: INTRUSION:85:Unknown person at entrance  
开发板响应: ACK:Result received
开发板动作: 蜂鸣器响起 + 警示灯闪烁
```

### 场景3: 清除报警
```
主机发送: CLEAR:100:All systems normal
开发板响应: ACK:Result received
开发板动作: 停止蜂鸣器 + 关闭警示灯
```

## 🎮 快速测试

1. **启动主机服务器**:
   ```bash
   python3 host_tcp_server.py
   ```

2. **选择自动测试模式**: 选择选项 `2`

3. **观察开发板响应**: 查看蜂鸣器和警示灯的动作

## 📊 系统状态监控

开发板会定期发送状态信息到主机：
```
STATUS:smoke=45.2,body=0,accel=0.98,beep=0,light=0,auto=1
```

包含传感器数据和当前报警状态，便于主机端监控开发板运行状态。

---

**您的d2智能安防系统现已完全配置为通过TCP接收图像识别结果并触发相应报警！** 🚀
