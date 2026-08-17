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

offset_x = 22
offset_y = 55  # 新原点偏移量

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

# 新增以下变量用于判断物体是否稳定
FRAME_COUNT_THRESHOLD = 5  # 连续多少帧识别结果相同则认为物体稳定，可根据实际情况调整
stable_count = 0  # 记录连续识别结果相同的帧数
prev_hex_data_with_priority = []  # 记录上一帧的十六进制数据列表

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
            original_msg_hex = hex(msg_a)[2:].zfill(2)  # 获取原始类别对应的十六进制，用于排序
            mapped_type = category_type_mapping.get(str(msg_a), original_msg_hex)  # 根据类别映射获取对应的类型
            msg_hex = hex(int(mapped_type))[2:].zfill(2)  # 获取映射后的十六进制，用于整合数据
        except ValueError:
            continue  # 如果转换整数失败，跳过该目标
        center_x = int(obj.x + obj.w / 2)
        center_y = int(obj.y + obj.h / 2)  # 计算中心坐标
        center_x_new = center_x - offset_x
        center_y_new = center_y - offset_y
        center_w = int(obj.w)
        center_h = int(obj.h)
        center_x_hex = hex(center_x_new)[2:].zfill(2)
        center_y_hex = hex(center_y_new)[2:].zfill(2)
        center_w_hex = hex(center_w)[2:].zfill(2)
        center_h_hex = hex(center_h)[2:].zfill(2)
        hex_data += "0x05" + "0x" + center_x_hex + "0x" + center_y_hex + "0x" + msg_hex + "0x" + center_w_hex + "0x" + center_h_hex + "0x03"  # 整合数据
        hex_data_with_priority.append((original_msg_hex, hex_data))  # 用原始十六进制作为优先级放入元组
        img.draw_string(obj.x, obj.y, msg, color=image.COLOR_RED)
        img.draw_rect(obj.x, obj.y, obj.w, obj.h, color=image.COLOR_RED)  # 画框
        img.draw_circle(int(center_x), int(center_y), 3, image.Color.from_rgb(255, 0, 0))  # 显示中心点
        center_x_str = str(center_x)  # 在图像上显示中心坐标，坐标值转换为字符串类型
        center_y_str = str(center_y)
        img.draw_string(int(center_x), int(center_y), "(" + center_x_str + "," + center_y_str + ")", color=image.COLOR_GREEN)
        img.draw_string(obj.x, obj.y, msg, color=image.COLOR_RED)

    hex_data_with_priority.sort(key=lambda x: x[0])  # 根据原始类别对应的十六进制（映射之前）对十六进制数据进行排序

    # 判断物体是否稳定，对比当前帧和上一帧识别到的十六进制数据列表是否相同
    if hex_data_with_priority == prev_hex_data_with_priority:
        stable_count += 1
    else:
        stable_count = 0
        prev_hex_data_with_priority = hex_data_with_priority.copy()

    has_detected = len(hex_data_with_priority) > 0  # 判断是否识别到目标（即hex_data_with_priority列表长度是否大于0）

    if not has_detected and incoming_data == b'\x08':  # 如果没有检测到数据且接收到0x08，重置整个程序相关状态，模拟重新运行程序
        data_sent_count = 0
        hex_data_with_priority.clear()
        data_to_send_hex = ""
        should_send_data = False
        initial_data_sent = False
        last_receive_time = time.time()
        continue

    if stable_count >= FRAME_COUNT_THRESHOLD:
        if not initial_data_sent and has_detected:  # 如果还没有发送初始的优先级最高的数据，且有检测到目标对象，就发送优先级最高的数据
            _, hex_data_to_send = hex_data_with_priority[0]
            data_to_send_hex += hex_data_to_send
            data_to_send_hex_no_prefix = data_to_send_hex.replace('0x', '')
            serial.write(bytes.fromhex(data_to_send_hex_no_prefix))
            print("data(hex): ", data_to_send_hex)
            data_sent_count += 1
            initial_data_sent = True

        if len(hex_data_with_priority) == 1 and has_detected and incoming_data == b'\x08':  # 针对只识别到一个数据的情况，单独添加逻辑处理后续接收到0x08时的发送行为
            if should_send_data:
                _, hex_data_to_send = hex_data_with_priority[0]
                data_to_send_hex += hex_data_to_send
                data_to_send_hex_no_prefix = data_to_send_hex.replace('0x', '')
                serial.write(bytes.fromhex(data_to_send_hex_no_prefix))
                print("data(hex): ", data_to_send_hex)
                should_send_data = False  # 发送完后暂停发送，等待下一次0x08
        elif should_send_data and data_sent_count < len(hex_data_with_priority) and has_detected:
            # 接收到0x08后，等待200毫秒再发送下一个优先级数据
            if incoming_data == b'\x08':
                time.sleep(0.2)  # 延时200毫秒，单位换算：200毫秒 = 0.2秒
                _, hex_data_to_send = hex_data_with_priority[data_sent_count]
                data_to_send_hex += hex_data_to_send
                data_to_send_hex_no_prefix = data_to_send_hex.replace('0x', '')
                serial.write(bytes.fromhex(data_to_send_hex_no_prefix))
                print("data(hex): ", data_to_send_hex)
                data_sent_count += 1

            should_send_data = False  # 发送完一个数据后，暂停发送，等待下一次接收到0x08

            if data_sent_count == len(hex_data_with_priority):  # 如果已经发送完优先级最低的数据（即最后一个数据）
                data_sent_count = 0
                hex_data_with_priority.clear()
                data_to_send_hex = ""
                should_send_data = False  # 重置发送标志位，确保下次重新等待0x08

    dis.show(img)#优先级是按映射之前排序的