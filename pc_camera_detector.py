import cv2
import json
import socket
from ultralytics import YOLO

# --- 配置 ---
# 重要：请将此处的 IP 地址替换为您 OpenHarmony 开发板的实际 IP 地址
DEVICE_IP = "192.168.10.21"  # 假设这是您开发板的 IP
DEVICE_PORT = 8888
# 您的 YOLO 模型文件路径
MODEL_PATH = 'yolov8n.pt'
# 检测的置信度阈值
CONFIDENCE_THRESHOLD = 0.6
# 要检测的目标类别 (在 COCO 数据集中, 0 代表 'person')
TARGET_CLASSES = [0]  # 0: person

# --- UDP Socket 初始化 ---
udp_socket = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
device_address = (DEVICE_IP, DEVICE_PORT)
print(f"将向此地址发送 UDP 警报: {DEVICE_IP}:{DEVICE_PORT}")

# --- 加载模型和摄像头 ---
try:
    model = YOLO(MODEL_PATH)
    print("YOLOv8 模型加载成功。")
except Exception as e:
    print(f"加载 YOLO 模型失败: {e}")
    print("请确保 'yolov8n.pt' 文件与此脚本位于同一目录下。")
    exit()

# 使用默认摄像头 (通常索引为 0)
cap = cv2.VideoCapture(0)
if not cap.isOpened():
    print("错误：无法打开摄像头。")
    exit()

print("摄像头已成功打开，开始实时检测...")

# --- 主循环 ---
try:
    while True:
        # 读取一帧图像
        ret, frame = cap.read()
        if not ret:
            print("错误：无法捕获图像帧。")
            break

        # 使用 YOLO 模型进行检测
        # verbose=False 表示不在控制台输出详细的检测日志
        results = model(frame, verbose=False)
        
        alert_sent_this_frame = False
        # 处理检测结果
        for result in results:
            if alert_sent_this_frame:
                break
            for box in result.boxes:
                # 检查检测到的物体类别是否为 'person' 且置信度达标
                if box.cls in TARGET_CLASSES and box.conf >= CONFIDENCE_THRESHOLD:
                    class_id = int(box.cls[0])
                    label = model.names[class_id]
                    confidence = float(box.conf[0])
                    
                    print(f"警报：检测到 '{label}'，置信度 {confidence:.2f}")

                    # 准备要发送的 JSON 数据
                    # 我们使用 "face_alert" 作为 type，以匹配您 C 代码中的解析逻辑
                    alert_message = {
                        "type": "face_alert",
                        "face_id": f"Detected: {label}",
                        "message": f"Confidence: {confidence:.2f}"
                    }
                    json_payload = json.dumps(alert_message)

                    # 通过 UDP 发送警报
                    try:
                        udp_socket.sendto(json_payload.encode('utf-8'), device_address)
                        print(f"已发送警报至开发板: {json_payload}")
                        # 每帧只发送一次警报，避免消息刷屏
                        alert_sent_this_frame = True 
                        break
                    except Exception as e:
                        print(f"发送 UDP 消息时出错: {e}")

        # 在窗口中显示带有检测框的实时画面
        annotated_frame = results[0].plot()
        cv2.imshow('YOLOv8 Real-Time Detection (Press "q" to exit)', annotated_frame)

        # 按 'q' 键退出循环
        if cv2.waitKey(1) & 0xFF == ord('q'):
            break
finally:
    # --- 清理资源 ---
    print("正在清理资源并关闭程序...")
    cap.release()
    cv2.destroyAllWindows()
    udp_socket.close()
    print("程序已退出。")
