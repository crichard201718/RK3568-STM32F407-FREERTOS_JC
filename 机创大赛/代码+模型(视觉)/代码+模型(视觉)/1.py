from maix import camera, display, image, nn, app
from maix import uart
import time

device = "/dev/ttyS0"  # 串口号
serial = uart.UART(device, 115200)  # 波特率

detector = nn.YOLOv5(model="/root/models/8.mud")  # 模型

cam = camera.Camera(detector.input_width(), detector.input_height(), detector.input_format())
dis = display.Display()

last_send_time = 0  # 记录上一次发送数据的时间
data_sent_count = 0  # 记录已经发送的数据个数

offset_x = 80
offset_y = 34  # 新原点偏移量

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

while not app.need_exit():
    img = cam.read()  # 读取摄像头图像
    objs = detector.detect(img, conf_th=0.5, iou_th=0.45)
    data_to_send_hex = ""  # 存储目标信息
    hex_data_with_priority = []  # 创建一个列表用于存储 (优先级, 十六进制数据) 元组
    center_x = 0
    center_y = 0  # 引入坐标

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

    if not has_detected:
        continue

    # 判断距离上次发送数据是否超过15秒，如果超过则按优先级发送一个数据
    if time.time() - last_send_time >= 15:
        if data_sent_count < len(hex_data_with_priority):
            _, hex_data_to_send = hex_data_with_priority[data_sent_count]
            data_to_send_hex += hex_data_to_send
            data_to_send_hex_no_prefix = data_to_send_hex.replace('0x', '')
            try:
                serial.write(bytes.fromhex(data_to_send_hex_no_prefix))
                print("data(hex): ", data_to_send_hex)
                data_sent_count += 1
                last_send_time = time.time()  # 更新上次发送数据的时间
            except ValueError as e:
                print(f"发送数据时格式错误，错误信息：{e}")
            except Exception as e:
                print(f"串口发送数据出现其他问题，错误信息：{e}")

        if data_sent_count == len(hex_data_with_priority):
            data_sent_count = 0  # 一轮发送完毕，重置计数器，准备下一轮发送

    dis.show(img)