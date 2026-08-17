from maix import camera, display, image, nn, app
from maix import uart
import time

device = "/dev/ttyS0"  # 串口号，根据实际情况修改
baud_rate = 115200  # 波特率，可按需调整
serial = uart.UART(device, baud_rate)  # 初始化串口

detector = nn.YOLOv5(model="/root/models/5.mud")

cam = camera.Camera(detector.input_width(), detector.input_height(), detector.input_format())
dis = display.Display()

offset_x = 40
offset_y = 57  # 新原点偏移量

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

last_send_time = 0  # 记录上一次发送数据的时间，用于控制发送频率
SEND_INTERVAL = 0.01  # 发送间隔时间，单位为秒，可根据实际需求调整

while not app.need_exit():
    img = cam.read()
    objs = detector.detect(img, conf_th=0.5, iou_th=0.45)
    data_to_send_hex = ""  # 用于存储要发送的十六进制数据
    for obj in objs:
        msg = f'{detector.labels[obj.class_id]}'  # 获取目标类别标签
        hex_data = ""  # 初始化单个目标的十六进制数据
        try:
            msg_a = int(msg)
            msg_hex = hex(msg_a)[2:].zfill(2)  # 将类别编号转换为十六进制字符串，并去除前缀0x后补零到2位
            mapped_type = category_type_mapping.get(str(msg_a), msg_hex)  # 根据类别映射获取对应的类型
            msg_hex = hex(int(mapped_type))[2:].zfill(2)
            hex_data += "0x" + msg_hex
            data_to_send_hex += hex_data + " "  # 每个物体的十六进制类别信息之间用空格隔开，方便接收端解析
        except ValueError:
            continue  # 如果转换整数失败，跳过该目标
        img.draw_rect(obj.x, obj.y, obj.w, obj.h, color=image.COLOR_RED)
        msg = f'{detector.labels[obj.class_id]}: {obj.score:.2f}'
        img.draw_string(obj.x, obj.y, msg, color=image.COLOR_RED)

    data_to_send_hex = data_to_send_hex.rstrip() # 去除末尾多余的空格
    if data_to_send_hex and (time.time() - last_send_time > SEND_INTERVAL):
        data_to_send_hex_no_prefix = data_to_send_hex.replace('0x', '')
        try:
            serial.write(bytes.fromhex(data_to_send_hex_no_prefix))
            print("已发送数据（十六进制）: ", data_to_send_hex)  # 打印发送的数据，方便查看发送情况
            last_send_time = time.time()
        except ValueError as e:
            print(f"发送数据时格式错误，错误信息：{e}")
        except Exception as e:
            print(f"串口发送数据出现其他问题，错误信息：{e}")

    dis.show(img)