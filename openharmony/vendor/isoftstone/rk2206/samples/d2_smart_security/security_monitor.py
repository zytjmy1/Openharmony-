#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
安防系统性能监控和日志模块
监控系统性能、记录检测结果、生成统计报告
"""

import json
import time
import logging
import threading
from datetime import datetime, timedelta
from pathlib import Path
import psutil
import cv2

class SecurityMonitor:
    def __init__(self, log_dir="logs"):
        self.log_dir = Path(log_dir)
        self.log_dir.mkdir(exist_ok=True)
        
        # 设置日志记录
        self._setup_logging()
        
        # 统计数据
        self.stats = {
            'start_time': time.time(),
            'total_frames': 0,
            'detections': 0,
            'unknown_faces': 0,
            'alarms_sent': 0,
            'avg_fps': 0,
            'cpu_usage': [],
            'memory_usage': [],
            'detection_history': []
        }
        
        # 监控线程
        self.monitoring = False
        self.monitor_thread = None
        
        # 性能监控间隔
        self.monitor_interval = 5  # 秒
        
    def _setup_logging(self):
        """设置日志记录"""
        # 创建日志文件名（按日期）
        log_file = self.log_dir / f"security_{datetime.now().strftime('%Y%m%d')}.log"
        
        # 配置日志格式
        logging.basicConfig(
            level=logging.INFO,
            format='%(asctime)s - %(levelname)s - %(message)s',
            handlers=[
                logging.FileHandler(log_file, encoding='utf-8'),
                logging.StreamHandler()
            ]
        )
        
        self.logger = logging.getLogger(__name__)
        self.logger.info("安防监控系统启动")
    
    def start_monitoring(self):
        """开始性能监控"""
        if self.monitoring:
            return
        
        self.monitoring = True
        self.monitor_thread = threading.Thread(target=self._monitor_performance)
        self.monitor_thread.daemon = True
        self.monitor_thread.start()
        self.logger.info("开始性能监控")
    
    def stop_monitoring(self):
        """停止性能监控"""
        self.monitoring = False
        if self.monitor_thread:
            self.monitor_thread.join(timeout=1)
        self.logger.info("停止性能监控")
    
    def _monitor_performance(self):
        """监控系统性能"""
        while self.monitoring:
            try:
                # 获取CPU和内存使用率
                cpu_percent = psutil.cpu_percent(interval=1)
                memory_percent = psutil.virtual_memory().percent
                
                # 记录性能数据
                self.stats['cpu_usage'].append(cpu_percent)
                self.stats['memory_usage'].append(memory_percent)
                
                # 保持最近100条记录
                if len(self.stats['cpu_usage']) > 100:
                    self.stats['cpu_usage'] = self.stats['cpu_usage'][-100:]
                    self.stats['memory_usage'] = self.stats['memory_usage'][-100:]
                
                # 如果资源使用过高，记录警告
                if cpu_percent > 80:
                    self.logger.warning(f"CPU使用率过高: {cpu_percent:.1f}%")
                if memory_percent > 80:
                    self.logger.warning(f"内存使用率过高: {memory_percent:.1f}%")
                
                time.sleep(self.monitor_interval)
                
            except Exception as e:
                self.logger.error(f"性能监控错误: {e}")
                time.sleep(self.monitor_interval)
    
    def log_frame_processed(self):
        """记录处理的帧数"""
        self.stats['total_frames'] += 1
        
        # 计算平均FPS
        elapsed_time = time.time() - self.stats['start_time']
        if elapsed_time > 0:
            self.stats['avg_fps'] = self.stats['total_frames'] / elapsed_time
    
    def log_detection(self, detection_type, confidence=0.0, bbox=None):
        """记录检测事件"""
        self.stats['detections'] += 1
        
        detection_data = {
            'timestamp': datetime.now().isoformat(),
            'type': detection_type,
            'confidence': confidence,
            'bbox': bbox
        }
        
        self.stats['detection_history'].append(detection_data)
        
        # 保持最近1000条检测记录
        if len(self.stats['detection_history']) > 1000:
            self.stats['detection_history'] = self.stats['detection_history'][-1000:]
        
        self.logger.info(f"检测到 {detection_type}, 置信度: {confidence:.2f}")
    
    def log_unknown_face(self, confidence=0.0, bbox=None):
        """记录陌生人脸检测"""
        self.stats['unknown_faces'] += 1
        self.log_detection('unknown_face', confidence, bbox)
        self.logger.warning(f"检测到陌生人脸! 置信度: {confidence:.2f}")
    
    def log_alarm_sent(self, success=True):
        """记录报警发送"""
        if success:
            self.stats['alarms_sent'] += 1
            self.logger.info("报警信号发送成功")
        else:
            self.logger.error("报警信号发送失败")
    
    def log_connection_status(self, connected=True, ip="", port=0):
        """记录连接状态"""
        if connected:
            self.logger.info(f"成功连接到开发板 {ip}:{port}")
        else:
            self.logger.error(f"连接开发板失败 {ip}:{port}")
    
    def save_screenshot(self, frame, event_type="detection"):
        """保存截图"""
        try:
            timestamp = datetime.now().strftime('%Y%m%d_%H%M%S')
            filename = self.log_dir / f"{event_type}_{timestamp}.jpg"
            cv2.imwrite(str(filename), frame)
            self.logger.info(f"截图已保存: {filename}")
            return str(filename)
        except Exception as e:
            self.logger.error(f"保存截图失败: {e}")
            return None
    
    def get_stats_summary(self):
        """获取统计摘要"""
        elapsed_time = time.time() - self.stats['start_time']
        
        summary = {
            '运行时间': f"{elapsed_time/3600:.1f} 小时",
            '处理帧数': self.stats['total_frames'],
            '平均FPS': f"{self.stats['avg_fps']:.1f}",
            '总检测数': self.stats['detections'],
            '陌生人脸': self.stats['unknown_faces'],
            '发送报警': self.stats['alarms_sent'],
            '当前CPU': f"{self.stats['cpu_usage'][-1] if self.stats['cpu_usage'] else 0:.1f}%",
            '当前内存': f"{self.stats['memory_usage'][-1] if self.stats['memory_usage'] else 0:.1f}%"
        }
        
        return summary
    
    def print_stats(self):
        """打印统计信息"""
        summary = self.get_stats_summary()
        print("\n" + "="*50)
        print("📊 系统统计信息")
        print("="*50)
        for key, value in summary.items():
            print(f"{key:12}: {value}")
        print("="*50)
    
    def save_daily_report(self):
        """保存日报告"""
        try:
            report_data = {
                'date': datetime.now().strftime('%Y-%m-%d'),
                'stats': self.stats.copy(),
                'summary': self.get_stats_summary()
            }
            
            # 移除大量历史数据以减小文件大小
            report_data['stats']['detection_history'] = report_data['stats']['detection_history'][-100:]
            report_data['stats']['cpu_usage'] = report_data['stats']['cpu_usage'][-100:]
            report_data['stats']['memory_usage'] = report_data['stats']['memory_usage'][-100:]
            
            report_file = self.log_dir / f"daily_report_{datetime.now().strftime('%Y%m%d')}.json"
            with open(report_file, 'w', encoding='utf-8') as f:
                json.dump(report_data, f, ensure_ascii=False, indent=2)
            
            self.logger.info(f"日报告已保存: {report_file}")
            
        except Exception as e:
            self.logger.error(f"保存日报告失败: {e}")
    
    def get_recent_detections(self, hours=24):
        """获取最近的检测记录"""
        cutoff_time = datetime.now() - timedelta(hours=hours)
        
        recent_detections = []
        for detection in self.stats['detection_history']:
            detection_time = datetime.fromisoformat(detection['timestamp'])
            if detection_time >= cutoff_time:
                recent_detections.append(detection)
        
        return recent_detections
    
    def cleanup_old_files(self, days=7):
        """清理旧的日志文件"""
        cutoff_date = datetime.now() - timedelta(days=days)
        
        for file_path in self.log_dir.iterdir():
            if file_path.is_file():
                file_time = datetime.fromtimestamp(file_path.stat().st_mtime)
                if file_time < cutoff_date:
                    try:
                        file_path.unlink()
                        self.logger.info(f"删除旧文件: {file_path}")
                    except Exception as e:
                        self.logger.error(f"删除文件失败 {file_path}: {e}")

# 示例用法
if __name__ == "__main__":
    # 创建监控实例
    monitor = SecurityMonitor()
    
    # 开始监控
    monitor.start_monitoring()
    
    try:
        # 模拟一些检测事件
        for i in range(10):
            monitor.log_frame_processed()
            if i % 3 == 0:
                monitor.log_detection('person', confidence=0.85)
            if i % 5 == 0:
                monitor.log_unknown_face(confidence=0.75)
            time.sleep(1)
        
        # 打印统计信息
        monitor.print_stats()
        
        # 保存报告
        monitor.save_daily_report()
        
    finally:
        monitor.stop_monitoring()
