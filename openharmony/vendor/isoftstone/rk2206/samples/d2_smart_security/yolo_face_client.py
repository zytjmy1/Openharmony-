#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
YOLO增强型人脸识别客户端
专门使用YOLO模型进行人脸检测和识别，提供更高的性能和准确性
"""

import cv2
import numpy as np
import socket
import struct
import time
import threading
import argparse
from pathlib import Path
import math

try:
    from ultralytics import YOLO
    import torch
    YOLO_AVAILABLE = True
    print("✅ YOLO库已加载")
except ImportError:
    YOLO_AVAILABLE = False
    print("❌ YOLO库未安装，请运行: pip install ultralytics torch")

try:
    import face_recognition
    FACE_RECOGNITION_AVAILABLE = True
    print("✅ face_recognition库已加载")
except ImportError:
    FACE_RECOGNITION_AVAILABLE = False
    print("⚠️ face_recognition库未安装，将使用YOLO进行基础检测")

class YOLOFaceClient:
    def __init__(self, target_ip="192.168.1.100", target_port=8888):
        self.target_ip = target_ip
        self.target_port = target_port
        self.socket = None
        self.running = False
        
        # YOLO模型
        self.yolo_model = None
        self.face_model = None
        
        # 人脸识别相关
        self.known_face_encodings = []
        self.known_face_names = []
        
        # 摄像头
        self.cap = None
        
        # 检测参数
        self.confidence_threshold = 0.5
        self.face_confidence_threshold = 0.3
        
        # 初始化模型
        self._initialize_models()
    
    def _initialize_models(self):
        """初始化YOLO模型"""
        if not YOLO_AVAILABLE:
            print("❌ YOLO不可用，无法初始化模型")
            return
        
        try:
            # 加载通用YOLO模型用于人体检测
            print("🔄 正在加载YOLOv8模型...")
            self.yolo_model = YOLO('yolov8n.pt')
            print("✅ YOLOv8通用模型加载成功")
            
            # 尝试加载专门的人脸检测模型
            try:
                print("🔄 正在加载YOLO人脸检测模型...")
                # 这里可以使用专门训练的人脸检测模型
                # 如果没有专门的人脸模型，使用通用模型检测人
                self.face_model = YOLO('yolov8n-face.pt')  # 如果有专门的人脸模型
                print("✅ YOLO人脸检测模型加载成功")
            except:
                print("⚠️ 专用人脸模型未找到，使用通用模型")
                self.face_model = self.yolo_model
                
        except Exception as e:
            print(f"❌ YOLO模型加载失败: {e}")
    
    def connect_to_board(self):
        """连接到开发板"""
        try:
            self.socket = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
            self.socket.settimeout(5)
            self.socket.connect((self.target_ip, self.target_port))
            print(f"✅ 成功连接到开发板 {self.target_ip}:{self.target_port}")
            return True
        except Exception as e:
            print(f"❌ 连接开发板失败: {e}")
            return False
    
    def send_alarm_command(self, cmd_type=2, param1=1, param2=1):
        """发送报警命令到开发板"""
        if not self.socket:
            print("❌ 未连接到开发板")
            return False
        
        try:
            # 构建命令数据包
            command_data = struct.pack('BBBB', cmd_type, param1, param2, 0)
            command_data += b'YOLO_FACE_ALARM' + b'\x00' * (64 - 15)
            
            self.socket.send(command_data)
            print(f"📡 发送报警命令: cmd_type={cmd_type}, param1={param1}, param2={param2}")
            return True
        except Exception as e:
            print(f"❌ 发送命令失败: {e}")
            # 尝试重新连接
            self.connect_to_board()
            return False
    
    def load_known_faces(self, faces_dir="known_faces"):
        """加载已知人脸特征"""
        if not FACE_RECOGNITION_AVAILABLE:
            print("⚠️ face_recognition库未安装，无法进行精确人脸识别")
            return
        
        faces_path = Path(faces_dir)
        if not faces_path.exists():
            print(f"📁 创建人脸目录: {faces_dir}")
            faces_path.mkdir(exist_ok=True)
            return
        
        supported_formats = ['*.jpg', '*.jpeg', '*.png', '*.bmp']
        loaded_count = 0
        
        for pattern in supported_formats:
            for image_path in faces_path.glob(pattern):
                try:
                    print(f"🔄 正在处理: {image_path.name}")
                    image = face_recognition.load_image_file(str(image_path))
                    face_encodings = face_recognition.face_encodings(image)
                    
                    if face_encodings:
                        self.known_face_encodings.append(face_encodings[0])
                        self.known_face_names.append(image_path.stem)
                        print(f"✅ 已加载人脸: {image_path.name}")
                        loaded_count += 1
                    else:
                        print(f"⚠️ 在 {image_path.name} 中未检测到清晰人脸")
                except Exception as e:
                    print(f"❌ 加载 {image_path.name} 失败: {e}")
        
        print(f"📊 总共加载了 {loaded_count} 张已知人脸")
    
    def detect_with_yolo(self, frame):
        """使用YOLO检测人脸/人体"""
        if not self.yolo_model:
            return False, []
        
        try:
            # 使用人脸模型优先检测
            if self.face_model != self.yolo_model:
                # 专门的人脸检测
                results = self.face_model(frame, conf=self.face_confidence_threshold, verbose=False)
            else:
                # 使用通用模型检测人
                results = self.yolo_model(frame, classes=[0], conf=self.confidence_threshold, verbose=False)
            
            detections = []
            for result in results:
                if result.boxes is not None:
                    for box in result.boxes:
                        conf = box.conf.item()
                        if conf > self.confidence_threshold:
                            x1, y1, x2, y2 = box.xyxy[0].cpu().numpy()
                            detections.append({
                                'bbox': (int(x1), int(y1), int(x2), int(y2)),
                                'confidence': conf,
                                'area': (x2-x1) * (y2-y1)
                            })
            
            # 按置信度排序
            detections.sort(key=lambda x: x['confidence'], reverse=True)
            return len(detections) > 0, detections
            
        except Exception as e:
            print(f"❌ YOLO检测失败: {e}")
            return False, []
    
    def recognize_faces(self, frame, detections):
        """识别检测到的人脸"""
        if not FACE_RECOGNITION_AVAILABLE or not self.known_face_encodings:
            # 如果没有人脸识别库或已知人脸，所有检测都视为陌生人
            return len(detections) > 0, len(detections) > 0
        
        try:
            # 缩放图像以提高处理速度
            scale_factor = 0.5
            small_frame = cv2.resize(frame, (0, 0), fx=scale_factor, fy=scale_factor)
            rgb_small_frame = cv2.cvtColor(small_frame, cv2.COLOR_BGR2RGB)
            
            # 调整检测框坐标
            scaled_locations = []
            for detection in detections:
                x1, y1, x2, y2 = detection['bbox']
                scaled_locations.append((
                    int(y1 * scale_factor), int(x2 * scale_factor),
                    int(y2 * scale_factor), int(x1 * scale_factor)
                ))
            
            if not scaled_locations:
                return False, False
            
            # 提取人脸特征
            face_encodings = face_recognition.face_encodings(rgb_small_frame, scaled_locations)
            
            unknown_faces = 0
            for face_encoding in face_encodings:
                matches = face_recognition.compare_faces(
                    self.known_face_encodings, face_encoding, tolerance=0.6
                )
                
                if not any(matches):
                    unknown_faces += 1
            
            return len(face_encodings) > 0, unknown_faces > 0
            
        except Exception as e:
            print(f"❌ 人脸识别失败: {e}")
            return len(detections) > 0, len(detections) > 0
    
    def draw_detections(self, frame, detections, unknown_face):
        """在图像上绘制检测结果"""
        for i, detection in enumerate(detections[:3]):  # 最多显示3个检测
            x1, y1, x2, y2 = detection['bbox']
            conf = detection['confidence']
            
            # 根据是否为陌生人选择颜色
            color = (0, 0, 255) if unknown_face else (0, 255, 0)  # 红色:陌生人, 绿色:已知
            
            # 绘制边框
            cv2.rectangle(frame, (x1, y1), (x2, y2), color, 2)
            
            # 绘制信息
            label = f"{'Unknown' if unknown_face else 'Known'} ({conf:.2f})"
            label_size = cv2.getTextSize(label, cv2.FONT_HERSHEY_SIMPLEX, 0.5, 2)[0]
            cv2.rectangle(frame, (x1, y1-label_size[1]-10), (x1+label_size[0], y1), color, -1)
            cv2.putText(frame, label, (x1, y1-5), cv2.FONT_HERSHEY_SIMPLEX, 0.5, (255, 255, 255), 2)
        
        return frame
    
    def start_detection(self, camera_index=0, show_preview=True):
        """开始人脸检测"""
        if not YOLO_AVAILABLE:
            print("❌ YOLO不可用，无法启动检测")
            return
        
        # 初始化摄像头
        self.cap = cv2.VideoCapture(camera_index)
        if not self.cap.isOpened():
            print(f"❌ 无法打开摄像头 {camera_index}")
            return
        
        # 设置摄像头参数
        self.cap.set(cv2.CAP_PROP_FRAME_WIDTH, 640)
        self.cap.set(cv2.CAP_PROP_FRAME_HEIGHT, 480)
        self.cap.set(cv2.CAP_PROP_FPS, 30)
        
        self.running = True
        last_alarm_time = 0
        alarm_cooldown = 3  # 报警冷却时间3秒
        frame_count = 0
        fps_time = time.time()
        
        print("🚀 开始YOLO人脸检测...")
        print("⌨️ 按键说明: 'q'=退出, 's'=测试报警, '+'=提高置信度, '-'=降低置信度")
        
        while self.running:
            ret, frame = self.cap.read()
            if not ret:
                print("❌ 读取摄像头失败")
                break
            
            frame = cv2.flip(frame, 1)  # 水平翻转
            
            # YOLO检测
            face_detected, detections = self.detect_with_yolo(frame)
            
            # 人脸识别
            face_recognized, unknown_face = self.recognize_faces(frame, detections)
            
            # 绘制检测结果
            if detections:
                frame = self.draw_detections(frame, detections, unknown_face)
            
            # 状态显示
            status_text = "No Detection"
            color = (0, 255, 0)
            
            if face_detected:
                if unknown_face:
                    status_text = "⚠️ UNKNOWN FACE DETECTED!"
                    color = (0, 0, 255)
                    
                    # 发送报警
                    current_time = time.time()
                    if current_time - last_alarm_time > alarm_cooldown:
                        if self.send_alarm_command():
                            last_alarm_time = current_time
                            print(f"🚨 检测到陌生人脸! 置信度: {detections[0]['confidence']:.2f}")
                else:
                    status_text = "✅ Known Face - Safe"
                    color = (0, 255, 0)
            
            # 计算FPS
            frame_count += 1
            if frame_count % 30 == 0:
                fps = 30 / (time.time() - fps_time)
                fps_time = time.time()
            else:
                fps = 0
            
            if show_preview:
                # 添加状态信息
                cv2.putText(frame, status_text, (10, 30), cv2.FONT_HERSHEY_SIMPLEX, 0.7, color, 2)
                cv2.putText(frame, f"Confidence: {self.confidence_threshold:.2f}", 
                           (10, 60), cv2.FONT_HERSHEY_SIMPLEX, 0.5, (255, 255, 255), 1)
                cv2.putText(frame, f"Detections: {len(detections)}", 
                           (10, 80), cv2.FONT_HERSHEY_SIMPLEX, 0.5, (255, 255, 255), 1)
                if fps > 0:
                    cv2.putText(frame, f"FPS: {fps:.1f}", 
                               (10, 100), cv2.FONT_HERSHEY_SIMPLEX, 0.5, (255, 255, 255), 1)
                
                cv2.imshow('YOLO Face Recognition Security', frame)
                
                key = cv2.waitKey(1) & 0xFF
                if key == ord('q'):
                    break
                elif key == ord('s'):
                    self.send_alarm_command()
                    print("📡 发送测试报警信号")
                elif key == ord('+') or key == ord('='):
                    self.confidence_threshold = min(0.9, self.confidence_threshold + 0.05)
                    print(f"📈 置信度阈值: {self.confidence_threshold:.2f}")
                elif key == ord('-'):
                    self.confidence_threshold = max(0.1, self.confidence_threshold - 0.05)
                    print(f"📉 置信度阈值: {self.confidence_threshold:.2f}")
            
            time.sleep(0.01)  # 减少CPU使用
    
    def stop(self):
        """停止检测"""
        self.running = False
        if self.cap:
            self.cap.release()
        if self.socket:
            self.socket.close()
        cv2.destroyAllWindows()
        print("🛑 检测已停止")

def main():
    parser = argparse.ArgumentParser(description='YOLO增强型人脸识别安防客户端')
    parser.add_argument('--ip', default='192.168.1.100', help='开发板IP地址')
    parser.add_argument('--port', type=int, default=8888, help='开发板TCP端口')
    parser.add_argument('--camera', type=int, default=0, help='摄像头索引')
    parser.add_argument('--faces-dir', default='known_faces', help='已知人脸目录')
    parser.add_argument('--no-preview', action='store_true', help='不显示预览窗口')
    parser.add_argument('--confidence', type=float, default=0.5, help='检测置信度阈值')
    
    args = parser.parse_args()
    
    if not YOLO_AVAILABLE:
        print("❌ YOLO库未安装，请运行: pip install ultralytics torch")
        return
    
    # 创建客户端
    client = YOLOFaceClient(args.ip, args.port)
    client.confidence_threshold = args.confidence
    
    # 连接到开发板
    if not client.connect_to_board():
        print("❌ 无法连接到开发板，程序将继续运行但无法发送报警")
    
    # 加载已知人脸
    client.load_known_faces(args.faces_dir)
    
    try:
        # 开始检测
        client.start_detection(args.camera, not args.no_preview)
    except KeyboardInterrupt:
        print("\n⏹️ 用户中断程序")
    finally:
        client.stop()

if __name__ == "__main__":
    main()
