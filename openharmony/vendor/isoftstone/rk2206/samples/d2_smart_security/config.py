#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
人脸识别安防系统配置文件
"""

# 开发板网络配置
BOARD_CONFIG = {
    # 开发板IP地址 - 请根据实际情况修改
    "IP": "192.168.10.19",  # 修改为您的开发板IP
    "PORT": 6666,
    
    # 如果不知道开发板IP，可以设置为None，程序会自动扫描
    # "IP": None,
}

# 摄像头配置
CAMERA_CONFIG = {
    "INDEX": 0,  # 摄像头索引，通常0是默认摄像头
    "SHOW_PREVIEW": True,  # 是否显示预览窗口
    "FLIP_HORIZONTAL": True,  # 是否水平翻转图像
}

# 人脸识别配置
FACE_RECOGNITION_CONFIG = {
    "KNOWN_FACES_DIR": "known_faces",  # 已知人脸目录
    "ALARM_COOLDOWN": 5,  # 报警冷却时间（秒）
    "CONFIDENCE_THRESHOLD": 0.6,  # 人脸匹配置信度阈值
    "DETECTION_INTERVAL": 0.1,  # 检测间隔（秒）
}

# 报警设备配置
ALARM_CONFIG = {
    "ENABLE_BEEP": False,  # 蜂鸣器开关 - 默认关闭，太吵
    "ENABLE_LIGHT": True,  # 警示灯开关
    "ENABLE_AUTO_MODE": True,  # 自动模式开关
    "BEEP_DURATION": 3,  # 蜂鸣器持续时间（秒）
}

# TCP命令类型
TCP_COMMANDS = {
    "GET_STATUS": 1,
    "SET_ALARM": 2,
    "SET_AUTO": 3,
    "BEEP_CONTROL": 4,
    "LIGHT_CONTROL": 5,
    "GET_SENSOR": 6,
    "HEARTBEAT": 7,
}

# 常用开发板IP地址范围（用于自动扫描）
IP_SCAN_RANGES = [
    "192.168.10.13/24",
    "192.168.2.1/24", 
    "10.0.0.0/24",
    "172.16.0.0/24",
]

# 调试配置
DEBUG_CONFIG = {
    "VERBOSE": True,  # 详细输出
    "LOG_TO_FILE": False,  # 是否记录到文件
    "LOG_FILE": "face_recognition.log",
}
