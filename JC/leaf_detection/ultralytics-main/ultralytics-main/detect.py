import cv2
import time
from ultralytics import YOLO

# 1. 加载模型 + 关闭所有控制台打印
model = YOLO('best.pt', verbose=False)

# 2. 打开摄像头
cap = cv2.VideoCapture(0)

# 检查摄像头是否成功打开
if not cap.isOpened():
    print("错误：无法打开摄像头")
    exit()

# ====================== 降低曝光 ======================
# 0=自动曝光, 1=手动曝光
cap.set(cv2.CAP_PROP_AUTO_EXPOSURE, 1)
# 数值越小越暗，根据自己摄像头调整：一般 -4~-10 之间
cap.set(cv2.CAP_PROP_EXPOSURE, -6)  

# 初始化 FPS 计算变量
prev_time = 0
current_time = 0

# 3. 循环读取视频流
while True:
    ret, frame = cap.read()
    if not ret:
        print("错误：无法接收视频帧")
        break

    # 推理 + 关闭打印
    results = model(frame, verbose=False)
    annotated_frame = results[0].plot()

    # --- 计算 FPS ---
    current_time = time.time()
    fps = 1 / (current_time - prev_time)
    prev_time = current_time

    # --- 在画面上显示 FPS ---
    cv2.putText(annotated_frame, f'FPS: {int(fps)}', (10, 40), cv2.FONT_HERSHEY_SIMPLEX, 1, (0, 255, 0), 2)

    # 显示画面
    cv2.imshow('YOLOv8 实时检测', annotated_frame)

    # 按 q 退出
    if cv2.waitKey(1) & 0xFF == ord('q'):
        break

# 释放资源
cap.release()
cv2.destroyAllWindows()