from ultralytics import YOLO

# 加载你自己训练好的最佳模型
model = YOLO('best.pt')

# 导出为 ONNX 格式（RKNN 转换的中间步骤）
model.export(format='onnx', imgsz=224, opset=11, dynamic=False)