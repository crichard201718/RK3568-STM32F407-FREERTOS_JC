from maix import camera, display, image, nn, app
from maix import uart
import time

device = "/dev/ttyS0"  # 串口号
serial = uart.UART(device, 115200)  # 波特率

detector = nn.YOLOv5(model="/root/models/3.mud")  # 模型

cam = camera.Camera(detector.input_width(), detector.input_height(), detector.input_format())
dis = display.Display()

last_send_time = 0  # 记录上一次发送数据的时间
data_sent_count = 0  # 记录已经发送的数据个数

offset_x = 40
offset_y = 57  # 新原点偏移量

should_send_data = False  # 新增标志位，用于判断是否满足发送条件

category_type_mapping = {
    "0": "1",
    "1": "1",
    "2": "1",
    "3": "2",
    "4": "2",
    "5": "2",
    "6": "3",
    "7": "3",
    "8": "3",
    "9": "4",
    "10": "4",
    "11": "4",
}  # 定义类别到类型的映射字典

initial_data_sent = False  # 标记是否已经发送过初始的优先级最高的数据

last_receive_time = time.time()  # 记录上一次接收到数据的时间，初始化为当前时间

stable_frame_count = 0  # 新增变量用于记录坐标稳定的连续帧数
STABLE_FRAME_THRESHOLD = 5  # 设定坐标稳定需要连续达到的帧数阈值，可根据实际调整
COORDINATE_ERROR_RANGE = 5  # 坐标误差范围，单位根据实际情况确定，这里假设为像素，可适当调整

# 初始化prev_hex_data_with_priority为一个空列表
prev_hex_data_with_priority = []  

while not app.need_exit():
    img = cam.read()  # 读取摄像头图像
    objs = detector.detect(img, conf_th=0.5, iou_th=0.45)
    data_to_send_hex = ""  # 存储目标信息
    hex_data_with_priority = []  # 创建一个列表用于存储 (优先级, 十六进制数据) 元组
    center_x = 0
    center_y = 0  # 引入坐标

    incoming_data = serial.read()  # 读取串口数据
    if incoming_data == b'\x08':  # 检查是否接收到十六进制的0x08
        should_send_data = True
        last_receive_time = time.time()  # 更新接收到数据的时间

    for obj in objs:
        msg = f'{detector.labels[obj.class_id]}'  # : {obj.score:.2f}'#移到第一段
        hex_data = ""  # 初始化hex_data
        try:
            msg_a = int(msg)
            msg_hex = hex(msg_a)[2:].zfill(2)
            mapped_type = category_type_mapping.get(str(msg_a), msg_hex)  # 根据类别映射获取对应的类型
            msg_hex = hex(int(mapped_type))[2:].zfill(2)
        except ValueError:
            continue  # 如果转换整数失败，跳过该目标
        center_x = int(obj.x + obj.w / 2)
        center_y = int(obj.y + obj.h / 2)  # 计算中心坐标
        center_x_new = center_x - offset_x
        center_y_new = center_y - offset_y
        # 判断中心坐标新值是否为负，如果为负则跳过当前物体的数据处理
        if center_x_new < 0 or center_y_new < 0:
            continue
        center_w = int(obj.w)
        center_h = int(obj.h)
        center_x_hex = hex(center_x_new)[2:].zfill(2)
        center_y_hex = hex(center_y_new)[2:].zfill(2)
        center_w_hex = hex(center_w)[2:].zfill(2)
        center_h_hex = hex(center_h)[2:].zfill(2)
        hex_data += "0x05" + "0x" + center_x_hex + "0x" + center_y_hex + "0x" + msg_hex + "0x" + center_w_hex + "0x" + center_h_hex + "0x03"  # 整合数据
        hex_data_with_priority.append((obj.class_id, hex_data))
        img.draw_string(obj.x, obj.y, msg, color=image.COLOR_RED)
        img.draw_rect(obj.x, obj.y, obj.w, obj.h, color=image.COLOR_RED)  # 画框
        img.draw_circle(int(center_x), int(center_y), 3, image.Color.from_rgb(255, 0, 0))  # 显示中心点
        center_x_str = str(center_x)  # 在图像上显示中心坐标，坐标值转换为字符串类型
        center_y_str = str(center_y)
        img.draw_string(int(center_x), int(center_y), "(" + center_x_str + "," + center_y_str + ")", color=image.COLOR_GREEN)
        img.draw_string(obj.x, obj.y, msg, color=image.COLOR_RED)

    hex_data_with_priority.sort(key=lambda x: x[0])  # 根据优先级（class_id）对十六进制数据进行排序

    has_detected = len(hex_data_with_priority) > 0  # 判断是否识别到目标（即hex_data_with_priority列表长度是否大于0）

    if has_detected and len(hex_data_with_priority) == len(prev_hex_data_with_priority):  # 判断物体坐标是否稳定（仅以中心坐标为例，可按需增加更多坐标对比）
        is_coordinate_stable = True
        for i in range(len(hex_data_with_priority)):
            current_obj_id, current_hex_data = hex_data_with_priority[i]
            prev_obj_id, prev_hex_data = prev_hex_data_with_priority[i]
            current_center_x_hex = current_hex_data[4:6].replace('0x', '')  # 提取坐标十六进制数据并去除0x前缀
            current_center_y_hex = current_hex_data[6:8].replace('0x', '')
            prev_center_x_hex = prev_hex_data[4:6].replace('0x', '')
            prev_center_y_hex = prev_hex_data[6:8].replace('0x', '')

            if current_center_x_hex:  # 添加判断确保提取的数据非空
                current_center_x = int(current_center_x_hex, 16)
            else:
                # print("当前提取的中心x坐标十六进制数据为空，可能存在数据异常，请检查相关逻辑")
                continue  # 直接跳过本次循环，继续下一个物体的坐标判断
            if current_center_y_hex:
                current_center_y = int(current_center_y_hex, 16)
            else:
                # print("当前提取的中心y坐标十六进制数据为空，可能存在数据异常，请检查相关逻辑")
                continue
            prev_center_x = int(prev_center_x_hex, 16)
            prev_center_y = int(prev_center_y_hex, 16)
            if abs(current_center_x - prev_center_x) > COORDINATE_ERROR_RANGE or abs(current_center_y - prev_center_y) > COORDINATE_ERROR_RANGE:
                is_coordinate_stable = False
                break
        if is_coordinate_stable:
            stable_frame_count += 1
            # print(f"物体坐标稳定，当前稳定帧数：{stable_frame_count}")
            if stable_frame_count >= STABLE_FRAME_THRESHOLD:
                if not initial_data_sent:  # 坐标稳定帧数达到阈值，进行数据发送
                    _, hex_data_to_send = hex_data_with_priority[0]
                    data_to_send_hex += hex_data_to_send
                    data_to_send_hex_no_prefix = data_to_send_hex.replace('0x', '')
                    serial.write(bytes.fromhex(data_to_send_hex_no_prefix))
                    print("data(hex): ", data_to_send_hex)
                    data_sent_count += 1
                    initial_data_sent = True
                elif should_send_data and data_sent_count < len(hex_data_with_priority):
                    if incoming_data == b'\x08':
                        time.sleep(0.2)  # 延时200毫秒，单位换算：200毫秒 = 0.2秒
                        _, hex_data_to_send = hex_data_with_priority[data_sent_count]
                        data_to_send_hex += hex_data_to_send
                        data_to_send_hex_no_prefix = data_to_send_hex.replace('0x', '')
                        serial.write(bytes.fromhex(data_to_send_hex_no_prefix))
                        print("data(hex): ", data_to_send_hex)
                        data_sent_count += 1
                    should_send_data = False
                elif data_sent_count == len(hex_data_with_priority):
                    data_sent_count = 0
                    hex_data_with_priority.clear()
                    data_to_send_hex = ""
                    should_send_data = False
        else:
            stable_frame_count = 0
            # print("物体坐标不稳定，等待稳定后发送数据...")
    else:
        stable_frame_count = 0
        prev_hex_data_with_priority = hex_data_with_priority.copy()

    if not has_detected and incoming_data == b'\x08':  # 如果没有检测到数据且接收到0x08，重置整个程序相关状态，模拟重新运行程序
        data_sent_count = 0
        hex_data_with_priority.clear()
        data_to_send_hex = ""
        should_send_data = False
        initial_data_sent = False
        last_receive_time = time.time()
        continue

    dis.show(img)