import cv2
import numpy as np
import onnxruntime as ort
import time

# ====================== 配置区域 ======================
ONNX_MODEL_PATH = 'best.onnx'       # 你的 ONNX 模型路径
IMG_SIZE = 224                      # 模型输入尺寸
CONF_THRESH = 0.3                   # 置信度阈值（建议 0.3~0.5）
NMS_THRESH = 0.45                   # NMS 的 IoU 阈值
# =======================================================

def letterbox(img, new_shape=(IMG_SIZE, IMG_SIZE), color=(114, 114, 114)):
    shape = img.shape[:2]
    r = min(new_shape[0] / shape[0], new_shape[1] / shape[1])
    new_unpad = (int(round(shape[1] * r)), int(round(shape[0] * r)))
    dw, dh = new_shape[1] - new_unpad[0], new_shape[0] - new_unpad[1]
    dw, dh = dw // 2, dh // 2
    img = cv2.resize(img, new_unpad, interpolation=cv2.INTER_LINEAR)
    top, bottom = dh, dh
    left, right = dw, dw
    img = cv2.copyMakeBorder(img, top, bottom, left, right, cv2.BORDER_CONSTANT, value=color)
    return img, (r, dw, dh)

def sigmoid(x):
    return 1 / (1 + np.exp(-x))

def nms(boxes, scores, iou_thresh):
    """
    非极大值抑制
    boxex: 数组，形状 (N, 4)，每行为 [x1, y1, x2, y2]
    scores: 数组，形状 (N,)
    返回保留的索引列表
    """
    indices = cv2.dnn.NMSBoxes(
        bboxes=boxes.tolist(),
        scores=scores.tolist(),
        score_threshold=0.0,   # 已在外部过滤
        nms_threshold=iou_thresh
    )
    if len(indices) > 0:
        return indices.flatten()
    return []

def find_available_camera(max_index=5):
    for i in range(max_index):
        cap = cv2.VideoCapture(i)
        if cap.isOpened():
            cap.release()
            return i
    return -1

def main():
    print("--> 加载 ONNX 模型...")
    try:
        session = ort.InferenceSession(ONNX_MODEL_PATH, providers=['CPUExecutionProvider'])
    except Exception as e:
        print(f"加载模型失败: {e}")
        return

    input_name = session.get_inputs()[0].name
    print("模型输入名称:", input_name, "形状:", session.get_inputs()[0].shape)

    cam_index = find_available_camera()
    if cam_index == -1:
        print("未找到可用摄像头！")
        return
    print(f"--> 使用摄像头索引: {cam_index}")
    cap = cv2.VideoCapture(cam_index)
    if not cap.isOpened():
        print("无法打开摄像头")
        return

    cap.set(cv2.CAP_PROP_AUTO_EXPOSURE, 1)
    cap.set(cv2.CAP_PROP_EXPOSURE, -6)

    print("按 'q' 退出，按 's' 保存当前帧调试信息")
    frame_count = 0

    while True:
        ret, frame = cap.read()
        if not ret:
            break

        frame_count += 1
        orig_h, orig_w = frame.shape[:2]

        # 预处理
        img_rgb = cv2.cvtColor(frame, cv2.COLOR_BGR2RGB)
        img_processed, (scale, dw, dh) = letterbox(img_rgb, (IMG_SIZE, IMG_SIZE))
        img_input = img_processed.astype(np.float32) / 255.0
        img_input = np.transpose(img_input, (2, 0, 1))
        img_input = np.expand_dims(img_input, axis=0)

        # 推理
        start = time.time()
        outputs = session.run(None, {input_name: img_input})
        infer_time = time.time() - start

        output = outputs[0]  # (1, 6, 1029)
        output = np.transpose(output, (0, 2, 1)).reshape(-1, 6)

        boxes = output[:, :4]       # cx, cy, w, h
        obj_conf = sigmoid(output[:, 4])
        cls_conf = sigmoid(output[:, 5])
        conf = obj_conf * cls_conf

        # 置信度过滤
        mask = conf > CONF_THRESH
        boxes = boxes[mask]
        conf = conf[mask]

        # 转换为 xyxy 格式
        if len(boxes) > 0:
            xyxy_boxes = np.zeros_like(boxes)
            xyxy_boxes[:, 0] = boxes[:, 0] - boxes[:, 2] / 2  # x1
            xyxy_boxes[:, 1] = boxes[:, 1] - boxes[:, 3] / 2  # y1
            xyxy_boxes[:, 2] = boxes[:, 0] + boxes[:, 2] / 2  # x2
            xyxy_boxes[:, 3] = boxes[:, 1] + boxes[:, 3] / 2  # y2

            # NMS
            keep = nms(xyxy_boxes, conf, NMS_THRESH)
            boxes = boxes[keep]
            xyxy_boxes = xyxy_boxes[keep]
            conf = conf[keep]
        else:
            xyxy_boxes = []

        # 调试信息
        if frame_count % 30 == 1:
            print(f"\n--- 帧 {frame_count} ---")
            print(f"  过滤前候选框: {len(output)}")
            print(f"  Sigmoid后 obj_conf max: {obj_conf.max():.4f}, cls_conf max: {cls_conf.max():.4f}")
            print(f"  置信度过滤后: {len(xyxy_boxes)} 个框")
            print(f"  NMS 后保留: {len(keep) if len(boxes)>0 else 0} 个框")

        # 绘制最终框
        for i, box in enumerate(xyxy_boxes):
            x1, y1, x2, y2 = box
            # 坐标还原
            x1 = (x1 - dw) / scale
            y1 = (y1 - dh) / scale
            x2 = (x2 - dw) / scale
            y2 = (y2 - dh) / scale

            x1 = max(0, min(orig_w, x1))
            y1 = max(0, min(orig_h, y1))
            x2 = max(0, min(orig_w, x2))
            y2 = max(0, min(orig_h, y2))

            cv2.rectangle(frame, (int(x1), int(y1)), (int(x2), int(y2)), (0, 255, 0), 2)
            cv2.putText(frame, f"{conf[i]:.2f}", (int(x1), int(y1)-5),
                        cv2.FONT_HERSHEY_SIMPLEX, 0.5, (0,255,0), 1)

        # FPS 显示
        fps = 1.0 / infer_time if infer_time > 0 else 0
        cv2.putText(frame, f"FPS: {fps:.1f}", (10, 30),
                    cv2.FONT_HERSHEY_SIMPLEX, 1, (0, 255, 0), 2)

        cv2.imshow("ONNX Detection + NMS", frame)

        key = cv2.waitKey(1) & 0xFF
        if key == ord('q'):
            break
        elif key == ord('s'):
            cv2.imwrite("debug_frame.jpg", frame)
            print(f"已保存画面，当前检测框数: {len(xyxy_boxes)}")

    cap.release()
    cv2.destroyAllWindows()

if __name__ == '__main__':
    main()