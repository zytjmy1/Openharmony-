#!/bin/bash

# D2智能安防系统 - 快速配置脚本
# 自动化配置网络、依赖安装和基础测试

echo "🚀 D2智能安防系统快速配置脚本"
echo "=================================="

# 获取当前脚本目录
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

# 颜色定义
RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
BLUE='\033[0;34m'
NC='\033[0m' # No Color

# 日志函数
log_info() {
    echo -e "${BLUE}[INFO]${NC} $1"
}

log_success() {
    echo -e "${GREEN}[SUCCESS]${NC} $1"
}

log_warning() {
    echo -e "${YELLOW}[WARNING]${NC} $1"
}

log_error() {
    echo -e "${RED}[ERROR]${NC} $1"
}

# 检查是否在正确的目录
check_directory() {
    if [[ ! -f "face_recognition_client.py" || ! -f "BUILD.gn" ]]; then
        log_error "请在 D2 智能安防项目目录中运行此脚本"
        exit 1
    fi
    log_success "项目目录检查通过"
}

# 检查Python环境
check_python() {
    log_info "检查Python环境..."
    
    if ! command -v python3 &> /dev/null; then
        log_error "Python3 未安装，请先安装Python3"
        exit 1
    fi
    
    if ! command -v pip3 &> /dev/null; then
        log_error "pip3 未安装，请先安装pip3"
        exit 1
    fi
    
    log_success "Python环境检查通过"
}

# 安装Python依赖
install_dependencies() {
    log_info "安装Python依赖包..."
    
    if [[ -f "install_deps.sh" ]]; then
        chmod +x install_deps.sh
        ./install_deps.sh
    else
        log_warning "install_deps.sh 未找到，手动安装依赖..."
        pip3 install opencv-python numpy face_recognition ultralytics
    fi
    
    log_success "依赖安装完成"
}

# 创建人脸目录
setup_face_directory() {
    log_info "设置人脸识别目录..."
    
    mkdir -p known_faces
    
    if [[ $(ls -A known_faces/ 2>/dev/null | wc -l) -eq 0 ]]; then
        log_warning "known_faces 目录为空"
        echo "请将目标人脸照片(JPG格式)放入 known_faces/ 目录"
        echo "示例: cp your_face.jpg known_faces/john.jpg"
    else
        face_count=$(ls known_faces/*.jpg 2>/dev/null | wc -l)
        log_success "发现 $face_count 个人脸文件"
    fi
}

# 获取用户输入的IP地址
get_board_ip() {
    log_info "配置开发板网络..."
    
    echo "请选择配置方式:"
    echo "1) 使用默认IP: 192.168.1.100"
    echo "2) 输入自定义IP地址"
    echo "3) 自动扫描网络寻找开发板"
    
    read -p "请选择 (1-3): " choice
    
    case $choice in
        1)
            BOARD_IP="192.168.1.100"
            log_info "使用默认IP: $BOARD_IP"
            ;;
        2)
            read -p "请输入开发板IP地址: " BOARD_IP
            log_info "使用自定义IP: $BOARD_IP"
            ;;
        3)
            log_info "扫描网络中的开发板..."
            python3 face_recognition_client.py --scan
            read -p "请输入扫描到的开发板IP: " BOARD_IP
            ;;
        *)
            log_warning "无效选择，使用默认IP: 192.168.1.100"
            BOARD_IP="192.168.1.100"
            ;;
    esac
}

# 测试网络连接
test_connection() {
    log_info "测试网络连接到 $BOARD_IP..."
    
    # ping测试
    if ping -c 1 -W 3 "$BOARD_IP" &> /dev/null; then
        log_success "Ping测试通过"
    else
        log_warning "Ping测试失败，但这可能是正常的"
    fi
    
    # TCP连接测试
    if [[ -f "tcp_test_client.py" ]]; then
        log_info "测试TCP连接..."
        python3 tcp_test_client.py --ip "$BOARD_IP" --test-connection
    fi
}

# 测试摄像头
test_camera() {
    log_info "测试摄像头设备..."
    
    if [[ -d "/dev" ]]; then
        camera_devices=$(ls /dev/video* 2>/dev/null | wc -l)
        if [[ $camera_devices -gt 0 ]]; then
            log_success "发现 $camera_devices 个摄像头设备"
            ls /dev/video* 2>/dev/null
        else
            log_warning "未检测到摄像头设备"
        fi
    fi
}

# 生成配置文件
generate_config() {
    log_info "生成运行配置..."
    
    cat > run_config.txt << EOF
# D2智能安防系统运行配置
BOARD_IP=$BOARD_IP
BOARD_PORT=8888
CAMERA_INDEX=0
CONFIDENCE_THRESHOLD=0.5
ALARM_COOLDOWN=5

# 生成时间: $(date)
EOF
    
    log_success "配置文件已保存到 run_config.txt"
}

# 提供运行建议
show_usage() {
    echo ""
    echo "🎯 配置完成！运行建议:"
    echo "=================================="
    echo ""
    echo "1. 基础人脸识别测试:"
    echo "   python3 face_recognition_client.py --ip $BOARD_IP"
    echo ""
    echo "2. YOLO增强版测试:"
    echo "   python3 yolo_face_client.py --ip $BOARD_IP"
    echo ""
    echo "3. 无界面模式运行:"
    echo "   python3 face_recognition_client.py --ip $BOARD_IP --no-preview"
    echo ""
    echo "4. TCP通信测试:"
    echo "   python3 tcp_test_client.py --ip $BOARD_IP --test-alarm"
    echo ""
    echo "5. 系统完整测试:"
    echo "   ./test_system.sh"
    echo ""
    echo "📋 运行时控制:"
    echo "   'q' - 退出程序"
    echo "   's' - 手动测试报警"
    echo "   '+' - 提高检测阈值"
    echo "   '-' - 降低检测阈值"
    echo ""
    echo "📁 重要文件:"
    echo "   - known_faces/     - 存放目标人脸照片"
    echo "   - run_config.txt   - 运行配置文件"
    echo "   - DEPLOYMENT_GUIDE.md - 详细部署指南"
    echo ""
}

# 主函数
main() {
    echo ""
    log_info "开始配置过程..."
    
    check_directory
    check_python
    install_dependencies
    setup_face_directory
    get_board_ip
    test_connection
    test_camera
    generate_config
    
    log_success "配置完成！"
    show_usage
}

# 处理中断信号
trap 'echo -e "\n${YELLOW}配置中断${NC}"; exit 1' INT

# 运行主函数
main "$@"
