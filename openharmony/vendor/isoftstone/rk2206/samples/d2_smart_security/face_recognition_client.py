#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
人脸识别TCP客户端
使用YOLO或人脸识别库检测人脸，与目标人脸比对，不匹配时向开发板发送报警信号
"""

import cv2
import numpy as np
import socket
import struct
import time
import threading
import argparse
from pathlib import Path
import ipaddress
import subprocess

# 导入配置文件
try:
    from config import BOARD_CONFIG, CAMERA_CONFIG, FACE_RECOGNITION_CONFIG, ALARM_CONFIG, TCP_COMMANDS, IP_SCAN_RANGES
except ImportError:
    print("配置文件 config.py 未找到，使用默认配置")
    BOARD_CONFIG = {"IP": "192.168.10.19", "PORT": 8889}
    CAMERA_CONFIG = {"INDEX": 0, "SHOW_PREVIEW": True, "FLIP_HORIZONTAL": True}
    FACE_RECOGNITION_CONFIG = {"KNOWN_FACES_DIR": "known_faces", "ALARM_COOLDOWN": 5}
    ALARM_CONFIG = {"ENABLE_BEEP": False, "ENABLE_LIGHT": True, "ENABLE_AUTO_MODE": True}
    TCP_COMMANDS = {"SET_ALARM": 2, "BEEP_CONTROL": 4, "LIGHT_CONTROL": 5}

# 尝试导入不同的人脸识别库
try:
    import face_recognition
    FACE_RECOGNITION_AVAILABLE = True
    print("使用 face_recognition 库")
except ImportError:
    FACE_RECOGNITION_AVAILABLE = False
    print("face_recognition 库未安装，将使用OpenCV的人脸检测")

try:
    from ultralytics import YOLO
    YOLO_AVAILABLE = True
    print("YOLO 库可用")
except ImportError:
    YOLO_AVAILABLE = False
    print("YOLO 库未安装")

class FaceRecognitionClient:
    def __init__(self, target_ip=None, target_port=None):
        # 使用配置文件中的默认值
        self.target_ip = target_ip or BOARD_CONFIG.get("IP", "192.168.10.19")
        self.target_port = target_port or BOARD_CONFIG.get("PORT", 8889)
        self.socket = None
        self.running = False
        
        # 人脸识别相关
        self.known_face_encodings = []
        self.known_face_names = []
        
        # 摄像头
        self.cap = None
        
        # 人脸检测器 (OpenCV备用方案)
        self.face_cascade = cv2.CascadeClassifier(
            cv2.data.haarcascades + 'haarcascade_frontalface_default.xml'
        )
        
        # YOLO模型 (如果可用)
        self.yolo_model = None
        if YOLO_AVAILABLE:
            try:
                # 使用YOLOv8n模型，如果没有会自动下载
                self.yolo_model = YOLO('yolov8n.pt')
                print("YOLO模型加载成功")
            except Exception as e:
                print(f"YOLO模型加载失败: {e}")
    
    def scan_for_board(self):
        """自动扫描局域网寻找开发板"""
        print("正在扫描局域网寻找开发板...")
        
        # 获取本机IP段
        try:
            result = subprocess.run(['ip', 'route', 'show', 'default'], 
                                  capture_output=True, text=True)
            if result.returncode == 0:
                # 提取默认网关
                lines = result.stdout.strip().split('\n')
                for line in lines:
                    if 'default via' in line:
                        parts = line.split()
                        gateway_ip = parts[2]
                        # 获取网段
                        ip_parts = gateway_ip.split('.')
                        network = f"{ip_parts[0]}.{ip_parts[1]}.{ip_parts[2]}.0/24"
                        print(f"检测到网段: {network}")
                        
                        # 扫描这个网段
                        for i in range(1, 255):
                            test_ip = f"{ip_parts[0]}.{ip_parts[1]}.{ip_parts[2]}.{i}"
                            if self.test_board_connection(test_ip):
                                return test_ip
        except Exception as e:
            print(f"自动网段检测失败: {e}")
        
        # 如果自动检测失败，使用预定义的网段
        for network in IP_SCAN_RANGES:
            try:
                net = ipaddress.IPv4Network(network, strict=False)
                for ip in net.hosts():
                    if self.test_board_connection(str(ip)):
                        return str(ip)
            except Exception as e:
                continue
        
        return None
    
    def test_board_connection(self, ip, timeout=1):
        """测试指定IP是否为开发板"""
        try:
            test_socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            test_socket.settimeout(timeout)
            result = test_socket.connect_ex((ip, self.target_port))
            test_socket.close()
            if result == 0:
                print(f"找到开发板: {ip}:{self.target_port}")
                return True
        except:
            pass
        return False
    
    def connect_to_board(self, max_retries=5, retry_delay=3):
        """连接到开发板，并在失败时重试"""
        # 如果IP为None，自动扫描
        if not self.target_ip:
            self.target_ip = self.scan_for_board()
            if not self.target_ip:
                print("未找到开发板，请检查网络连接或手动指定IP地址")
                return False
        
        for i in range(max_retries):
            try:
                print(f"正在尝试连接到开发板 {self.target_ip}:{self.target_port} (第 {i+1}/{max_retries} 次)...")
                self.socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
                self.socket.settimeout(5) # 设置5秒超时
                self.socket.connect((self.target_ip, self.target_port))
                print(f"成功连接到开发板 {self.target_ip}:{self.target_port}")
                
                # 连接成功后，先关闭蜂鸣器（如果配置为关闭）
                if not ALARM_CONFIG.get("ENABLE_BEEP", True):
                    self.send_beep_control(False)
                    print("已根据配置关闭蜂鸣器")
                
                return True
            except Exception as e:
                print(f"连接开发板失败: {e}")
                if i < max_retries - 1:
                    print(f"{retry_delay}秒后重试...")
                    time.sleep(retry_delay)
                else:
                    print("已达到最大重试次数，连接失败。")
                    return False

    def send_alarm_command(self, cmd_type=None, param1=1, param2=1):
        """发送报警命令到开发板"""
        if cmd_type is None:
            cmd_type = TCP_COMMANDS.get("SET_ALARM", 2)

        if not self.socket:
            print("错误：Socket未连接，无法发送命令。")
            return False
        
        try:
            # 根据配置决定是否启用蜂鸣器
            if cmd_type == TCP_COMMANDS.get("SET_ALARM", 2):
                # 如果是报警命令，检查蜂鸣器设置
                if not ALARM_CONFIG.get("ENABLE_BEEP", True):
                    print("蜂鸣器已在配置中禁用，只启动警示灯")
                    # 只启动警示灯，不启动蜂鸣器
                    self.send_light_control(True)
                    return True
            
            # 根据tcp_server.h中的结构体格式发送命令
            command_data = struct.pack('BBBB', cmd_type, param1, param2, 0)
            command_data += b'FACE_RECOGNITION_ALARM' + b'\x00' * (64 - 22)  # 填充到64字节
            
            self.socket.send(command_data)
            print(f"发送报警命令: cmd_type={cmd_type}, param1={param1}, param2={param2}")
            return True
        except Exception as e:
            print(f"发送命令失败: {e}")
            return False
    
    def send_beep_control(self, enable):
        """控制蜂鸣器开关"""
        cmd_type = TCP_COMMANDS.get("BEEP_CONTROL", 4)
        param1 = 1 if enable else 0
        return self.send_command(cmd_type, param1, 0)
    
    def send_light_control(self, enable):
        """控制警示灯开关"""
        cmd_type = TCP_COMMANDS.get("LIGHT_CONTROL", 5)
        param1 = 1 if enable else 0
        return self.send_command(cmd_type, param1, 0)
    
    def send_command(self, cmd_type, param1=0, param2=0):
        """发送通用命令"""
        if not self.socket:
            return False
        
        try:
            command_data = struct.pack('BBBB', cmd_type, param1, param2, 0)
            command_data += b'FACE_CLIENT_CMD' + b'\x00' * (64 - 15)  # 填充到64字节
            
            self.socket.send(command_data)
            print(f"发送命令: cmd_type={cmd_type}, param1={param1}, param2={param2}")
            return True
        except Exception as e:
            print(f"发送命令失败: {e}")
            return False
    
    def load_known_faces(self, faces_dir="known_faces"):
        """加载已知人脸"""
        if not FACE_RECOGNITION_AVAILABLE:
            print("face_recognition库未安装，无法加载人脸特征")
            return
        
        faces_path = Path(faces_dir)
        if not faces_path.exists():
            print(f"人脸目录 {faces_dir} 不存在，请创建并放入目标人脸图片")
            return
        
        for image_path in faces_path.glob("*.jpg"):
            try:
                # 加载图片
                image = face_recognition.load_image_file(str(image_path))
                # 提取人脸特征
                face_encodings = face_recognition.face_encodings(image)
                
                if face_encodings:
                    self.known_face_encodings.append(face_encodings[0])
                    self.known_face_names.append(image_path.stem)
                    print(f"加载人脸: {image_path.name}")
                else:
                    print(f"在 {image_path.name} 中未检测到人脸")
            except Exception as e:
                print(f"加载 {image_path.name} 失败: {e}")
    
    def detect_faces_opencv(self, frame):
        """使用OpenCV检测人脸 (备用方案)"""
        gray = cv2.cvtColor(frame, cv2.COLOR_BGR2GRAY)
        faces = self.face_cascade.detectMultiScale(
            gray, scaleFactor=1.1, minNeighbors=5, minSize=(30, 30)
        )
        return len(faces) > 0, faces
    
    def detect_faces_yolo(self, frame):
        """使用YOLO检测人脸"""
        if not self.yolo_model:
            return False, []
        
        try:
            results = self.yolo_model(frame, classes=[0])  # 0是人的类别
            
            persons_detected = False
            boxes = []
            
            for result in results:
                if result.boxes is not None:
                    for box in result.boxes:
                        if box.conf > 0.5:  # 置信度阈值
                            persons_detected = True
                            x1, y1, x2, y2 = box.xyxy[0].cpu().numpy()
                            boxes.append((int(x1), int(y1), int(x2-x1), int(y2-y1)))
            
            return persons_detected, boxes
        except Exception as e:
            print(f"YOLO检测失败: {e}")
            return False, []
    
    def recognize_faces(self, frame):
        """识别人脸并判断是否为已知人脸"""
        if not FACE_RECOGNITION_AVAILABLE or not self.known_face_encodings:
            # 如果没有face_recognition库或没有已知人脸，只做检测
            if YOLO_AVAILABLE and self.yolo_model:
                detected, _ = self.detect_faces_yolo(frame)
            else:
                detected, _ = self.detect_faces_opencv(frame)
            return detected, not detected  # 检测到人脸就认为是陌生人
        
        # 使用face_recognition进行精确识别
        try:
            # 缩小图片以提高处理速度
            small_frame = cv2.resize(frame, (0, 0), fx=0.25, fy=0.25)
            rgb_small_frame = small_frame[:, :, ::-1]
            
            # 检测人脸位置和特征
            face_locations = face_recognition.face_locations(rgb_small_frame)
            face_encodings = face_recognition.face_encodings(rgb_small_frame, face_locations)
            
            face_detected = len(face_locations) > 0
            unknown_face = False
            
            for face_encoding in face_encodings:
                # 与已知人脸比较
                matches = face_recognition.compare_faces(self.known_face_encodings, face_encoding)
                
                if not any(matches):
                    unknown_face = True
                    break
            
            return face_detected, unknown_face
        except Exception as e:
            print(f"人脸识别失败: {e}")
            return False, False
    
    def start_detection(self, camera_index=0, show_preview=True):
        """开始人脸检测"""
        # 初始化摄像头
        self.cap = cv2.VideoCapture(camera_index)
        if not self.cap.isOpened():
            print(f"无法打开摄像头 {camera_index}")
            return
        
        self.running = True
        last_alarm_time = 0
        alarm_cooldown = 5  # 报警冷却时间5秒
        
        print("开始人脸检测...")
        print("按 'q' 退出，按 's' 发送测试报警")
        
        while self.running:
            ret, frame = self.cap.read()
            if not ret:
                print("读取摄像头失败")
                break
            
            # 翻转图像（如果需要）
            frame = cv2.flip(frame, 1)
            
            # 人脸检测和识别
            face_detected, unknown_face = self.recognize_faces(frame)
            
            # 在图像上显示状态
            status_text = "No Face"
            color = (0, 255, 0)  # 绿色
            
            if face_detected:
                if unknown_face:
                    status_text = "Unknown Face - ALARM!"
                    color = (0, 0, 255)  # 红色
                    
                    # 发送报警信号
                    current_time = time.time()
                    if current_time - last_alarm_time > alarm_cooldown:
                        if self.send_alarm_command():
                            last_alarm_time = current_time
                            print("检测到陌生人脸，已发送报警信号！")
                else:
                    status_text = "Known Face - Safe"
                    color = (0, 255, 0)  # 绿色
            
            if show_preview:
                cv2.putText(frame, status_text, (10, 30), 
                           cv2.FONT_HERSHEY_SIMPLEX, 1, color, 2)
                cv2.imshow('Face Recognition Security', frame)
                
                key = cv2.waitKey(1) & 0xFF
                if key == ord('q'):
                    break
                elif key == ord('s'):
                    # 手动发送测试报警
                    self.send_alarm_command()
                    print("发送测试报警信号")
            
            time.sleep(0.1)  # 减少CPU使用
    
    def stop(self):
        """停止检测"""
        self.running = False
        if self.cap:
            self.cap.release()
        if self.socket:
            self.socket.close()
        cv2.destroyAllWindows()

def main():
    parser = argparse.ArgumentParser(description='人脸识别安防客户端')
    parser.add_argument('--ip', default=None, help='开发板IP地址 (默认: 自动扫描)')
    parser.add_argument('--port', type=int, default=8889, help='开发板TCP端口')
    parser.add_argument('--camera', type=int, default=CAMERA_CONFIG.get("INDEX", 0), help='摄像头索引')
    parser.add_argument('--faces-dir', default=FACE_RECOGNITION_CONFIG.get("KNOWN_FACES_DIR", "known_faces"), help='已知人脸目录')
    parser.add_argument('--no-preview', action='store_true', help='不显示预览窗口')
    
    args = parser.parse_args()
    
    # 创建客户端
    client = FaceRecognitionClient(args.ip, args.port)
    
    # 连接到开发板
    if not client.connect_to_board(max_retries=10, retry_delay=5): # 增加重试次数和延迟
        print("无法连接到开发板，程序退出")
        return
    
    # 加载已知人脸
    client.load_known_faces(args.faces_dir)
    
    try:
        # 开始检测
        client.start_detection(args.camera, not args.no_preview)
    except KeyboardInterrupt:
        print("\n用户中断程序")
    finally:
        client.stop()

if __name__ == "__main__":
    main()
