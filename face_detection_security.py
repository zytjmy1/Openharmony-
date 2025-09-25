#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
人脸识别安防系统 - PC端
功能：
1. 使用USB摄像头捕获实时视频
2. 加载 'known_faces' 文件夹中的已知人脸
3. 实时检测和识别人脸
4. 识别为已知人脸时，发送 "welcome" UDP消息
5. 识别为未知人脸时，发送 "alert" UDP消息
"""

import cv2
import socket
import json
import time
import os
import numpy as np
import face_recognition
from ultralytics import YOLO # 保留YOLO以备将来扩展，但当前主要逻辑不使用

class FaceSecuritySystem:
    def __init__(self, config_path='config.json'):
        # 加载配置
        with open(config_path, 'r', encoding='utf-8') as f:
            config = json.load(f)
            
        # 开发板配置
        self.board_ip = config['board']['ip']
        self.board_port = config['board']['port']
        
        # 摄像头配置
        self.camera_index = config['camera']['index']
        self.cap = None
        
        # 人脸识别配置
        self.known_face_encodings = []
        self.known_face_names = []
        self.known_faces_dir = "known_faces"
        
        # 系统状态
        self.running = False
        self.alert_cooldown = config['detection']['alert_cooldown']
        self.last_alert_time = 0
        self.last_welcome_time = 0
        self.last_person_name = ""

    def load_known_faces(self):
        """从 known_faces 文件夹加载人脸"""
        print("正在加载已知人脸...")
        if not os.path.exists(self.known_faces_dir):
            print(f"错误: 找不到 '{self.known_faces_dir}' 文件夹。请创建该文件夹并放入授权人员的照片。")
            return False
            
        for filename in os.listdir(self.known_faces_dir):
            if filename.lower().endswith(('.png', '.jpg', '.jpeg')):
                try:
                    path = os.path.join(self.known_faces_dir, filename)
                    name = os.path.splitext(filename)[0]
                    
                    image = face_recognition.load_image_file(path)
                    encodings = face_recognition.face_encodings(image)
                    
                    if encodings:
                        self.known_face_encodings.append(encodings[0])
                        self.known_face_names.append(name)
                        print(f" - 已加载人脸: {name}")
                    else:
                        print(f" - 警告: 在 '{filename}' 中未检测到人脸。")
                except Exception as e:
                    print(f"加载人脸 '{filename}' 失败: {e}")
        
        if not self.known_face_encodings:
            print("警告: 未加载任何已知人脸。系统将把所有检测到的人脸视为陌生人。")
        else:
            print("已知人脸加载完毕。")
        return True

    def init_camera(self):
        """初始化摄像头"""
        self.cap = cv2.VideoCapture(self.camera_index)
        if not self.cap.isOpened():
            print("错误：无法打开摄像头")
            return False
        
        # 设置摄像头参数
        self.cap.set(cv2.CAP_PROP_FRAME_WIDTH, 640)
        self.cap.set(cv2.CAP_PROP_FRAME_HEIGHT, 480)
        self.cap.set(cv2.CAP_PROP_FPS, 30)
        
        print("摄像头初始化成功")
        return True
    
    def send_udp_message(self, message_type, data):
        """发送UDP消息到开发板"""
        try:
            sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
            
            payload = {
                "type": message_type,
                "timestamp": int(time.time()),
                "data": data
            }
            
            message = json.dumps(payload, ensure_ascii=False)
            sock.sendto(message.encode('utf-8'), (self.board_ip, self.board_port))
            sock.close()
            
            print(f"消息已发送: {payload}")
            
        except Exception as e:
            print(f"发送UDP消息失败: {e}")

    def process_frame(self, frame):
        """处理单帧图像：检测并识别人脸"""
        # 缩小帧以加快处理速度
        small_frame = cv2.resize(frame, (0, 0), fx=0.25, fy=0.25)
        # 将图像从BGR颜色（OpenCV使用）转换为RGB颜色（face_recognition使用）
        rgb_small_frame = cv2.cvtColor(small_frame, cv2.COLOR_BGR2RGB)

        # 找到当前帧中的所有人脸及其编码
        face_locations = face_recognition.face_locations(rgb_small_frame)
        face_encodings = face_recognition.face_encodings(rgb_small_frame, face_locations)

        current_time = time.time()

        for face_encoding, face_location in zip(face_encodings, face_locations):
            # 将人脸与已知人脸进行比较
            matches = face_recognition.compare_faces(self.known_face_encodings, face_encoding)
            name = "Unknown"

            # 使用第一个匹配上的已知人脸
            if True in matches:
                first_match_index = matches.index(True)
                name = self.known_face_names[first_match_index]

            # 恢复人脸位置坐标的尺寸
            top, right, bottom, left = face_location
            top *= 4
            right *= 4
            bottom *= 4
            left *= 4

            # 根据识别结果执行操作
            if name != "Unknown":
                # 识别为熟人
                if current_time - self.last_welcome_time > self.alert_cooldown or name != self.last_person_name:
                    self.send_udp_message("welcome", {"name": name})
                    self.last_welcome_time = current_time
                    self.last_person_name = name
                
                # 绘制绿色框和标签
                cv2.rectangle(frame, (left, top), (right, bottom), (0, 255, 0), 2)
                cv2.putText(frame, name, (left + 6, bottom - 6), cv2.FONT_HERSHEY_DUPLEX, 0.8, (255, 255, 255), 1)
            else:
                # 识别为陌生人
                if current_time - self.last_alert_time > self.alert_cooldown:
                    self.send_udp_message("alert", {"message": "Unauthorized person detected"})
                    self.last_alert_time = current_time
                
                # 绘制红色框和标签
                cv2.rectangle(frame, (left, top), (right, bottom), (0, 0, 255), 2)
                cv2.putText(frame, "UNAUTHORIZED", (left + 6, bottom - 6), cv2.FONT_HERSHEY_DUPLEX, 0.8, (255, 255, 255), 1)

        return frame
    
    def run(self):
        """运行主循环"""
        if not self.init_camera():
            return
        
        if not self.load_known_faces():
            # 即使没有已知人脸，也允许继续运行，以检测陌生人
            pass
        
        self.running = True
        print("人脸安防系统启动...")
        print(f"目标开发板: {self.board_ip}:{self.board_port}")
        print("按 'q' 键退出")
        
        try:
            while self.running:
                ret, frame = self.cap.read()
                if not ret:
                    print("无法读取摄像头数据")
                    break
                
                # 处理帧
                processed_frame = self.process_frame(frame)
                
                # 显示结果
                cv2.imshow('Face Security System', processed_frame)
                
                # 检查退出键
                key = cv2.waitKey(1) & 0xFF
                if key == ord('q'):
                    break
                    
        except KeyboardInterrupt:
            print("程序被用户中断")
        
        finally:
            self.cleanup()
    
    def cleanup(self):
        """清理资源"""
        self.running = False
        if self.cap:
            self.cap.release()
        cv2.destroyAllWindows()
        print("系统已关闭")

def main():
    system = FaceSecuritySystem()
    system.run()

if __name__ == "__main__":
    main()
