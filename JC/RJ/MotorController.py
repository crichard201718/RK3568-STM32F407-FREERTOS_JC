import sys
import serial
import serial.tools.list_ports
import re
from PyQt5.QtWidgets import (QApplication, QMainWindow, QWidget, QVBoxLayout,
                             QHBoxLayout, QGridLayout, QGroupBox, QLabel,
                             QPushButton, QComboBox, QLineEdit, QCheckBox,
                             QSlider, QTextEdit, QMessageBox)
from PyQt5.QtCore import Qt, QTimer

class MotorControlApp(QMainWindow):
    def __init__(self):
        super().__init__()
        self.setWindowTitle("多轴运动控制上位机 - CZR")
        self.ser = None
        self.timer = QTimer()
        self.timer.timeout.connect(self.update_status)

        self.init_ui()
        self.refresh_ports()

    def init_ui(self):
        central = QWidget()
        self.setCentralWidget(central)
        main_layout = QVBoxLayout(central)

        # ---- 串口控制区 ----
        serial_group = QGroupBox("串口设置")
        serial_layout = QHBoxLayout()
        self.cb_port = QComboBox()
        self.cb_baud = QComboBox()
        self.cb_baud.addItems(["115200", "9600", "57600"])
        self.btn_scan = QPushButton("扫描端口")
        self.btn_open = QPushButton("打开串口")
        self.btn_open.setCheckable(True)
        self.btn_open.clicked.connect(self.toggle_serial)
        self.btn_scan.clicked.connect(self.refresh_ports)
        serial_layout.addWidget(QLabel("端口:"))
        serial_layout.addWidget(self.cb_port)
        serial_layout.addWidget(QLabel("波特率:"))
        serial_layout.addWidget(self.cb_baud)
        serial_layout.addWidget(self.btn_scan)
        serial_layout.addWidget(self.btn_open)
        serial_layout.addStretch()
        serial_group.setLayout(serial_layout)
        main_layout.addWidget(serial_group)

        # ---- 步进电机区 ----
        stepper_group = QGroupBox("步进电机控制")
        stepper_layout = QGridLayout()

        # 闭环 MOVE
        stepper_layout.addWidget(QLabel("闭环移动"), 0, 0)
        self.cb_axis_move = QComboBox()
        self.cb_axis_move.addItems(["1", "2", "3"])
        self.le_pos_move = QLineEdit("51200")
        self.btn_move = QPushButton("MOVE")
        self.btn_move.clicked.connect(lambda: self.send_command("MOVE"))
        stepper_layout.addWidget(self.cb_axis_move, 0, 1)
        stepper_layout.addWidget(self.le_pos_move, 0, 2)
        stepper_layout.addWidget(self.btn_move, 0, 3)

        # SPEED
        stepper_layout.addWidget(QLabel("速度设置"), 1, 0)
        self.le_accel = QLineEdit("100")
        self.le_rpm = QLineEdit("1000")
        self.btn_speed = QPushButton("SPEED")
        self.btn_speed.clicked.connect(lambda: self.send_command("SPEED"))
        stepper_layout.addWidget(QLabel("加速:"), 1, 1)
        stepper_layout.addWidget(self.le_accel, 1, 2)
        stepper_layout.addWidget(QLabel("RPM:"), 1, 3)
        stepper_layout.addWidget(self.le_rpm, 1, 4)
        stepper_layout.addWidget(self.btn_speed, 1, 5)

        # 开环 MOVE_E1
        stepper_layout.addWidget(QLabel("开环移动"), 2, 0)
        self.cb_axis_e1 = QComboBox()
        self.cb_axis_e1.addItems(["1", "2", "3"])
        self.cb_dir = QComboBox()
        self.cb_dir.addItems(["0(正转)", "1(反转)"])
        self.le_accel_e1 = QLineEdit("100")
        self.le_speed_e1 = QLineEdit("200")
        self.le_pos_e1 = QLineEdit("51200")
        self.btn_move_e1 = QPushButton("MOVE_E1")
        self.btn_move_e1.clicked.connect(lambda: self.send_command("MOVE_E1"))
        stepper_layout.addWidget(self.cb_axis_e1, 2, 1)
        stepper_layout.addWidget(self.cb_dir, 2, 2)
        stepper_layout.addWidget(self.le_accel_e1, 2, 3)
        stepper_layout.addWidget(self.le_speed_e1, 2, 4)
        stepper_layout.addWidget(self.le_pos_e1, 2, 5)
        stepper_layout.addWidget(self.btn_move_e1, 2, 6)

        stepper_group.setLayout(stepper_layout)
        main_layout.addWidget(stepper_group)

        # ---- 继电器区 ----
        relay_group = QGroupBox("继电器控制")
        relay_layout = QHBoxLayout()
        self.relay_checks = []
        for i in range(1, 9):
            cb = QCheckBox(f"继电器{i}")
            cb.stateChanged.connect(lambda state, idx=i: self.on_relay_changed(idx, state))
            relay_layout.addWidget(cb)
            self.relay_checks.append(cb)
        relay_group.setLayout(relay_layout)
        main_layout.addWidget(relay_group)

        # ---- 舵机区 ----
        servo_group = QGroupBox("舵机控制 (0~180°)")
        servo_layout = QHBoxLayout()
        self.servo_sliders = []
        for i in range(1, 5):
            vbox = QVBoxLayout()
            vbox.addWidget(QLabel(f"舵机{i}"))
            slider = QSlider(Qt.Vertical)
            slider.setRange(0, 180)
            slider.setValue(90)
            slider.valueChanged.connect(lambda val, idx=i: self.on_servo_changed(idx, val))
            self.servo_sliders.append(slider)
            vbox.addWidget(slider)
            servo_layout.addLayout(vbox)
        servo_group.setLayout(servo_layout)
        main_layout.addWidget(servo_group)

        # ---- 直流电机区 ----
        motor_group = QGroupBox("直流电机控制")
        motor_layout = QHBoxLayout()
        self.motor_combos = []
        for i in range(1, 6):
            vbox = QVBoxLayout()
            vbox.addWidget(QLabel(f"电机{i}"))
            combo = QComboBox()
            combo.addItems(["停止", "正转", "反转"])
            combo.currentIndexChanged.connect(lambda idx, motor=i: self.on_motor_changed(motor, idx))
            vbox.addWidget(combo)
            motor_layout.addLayout(vbox)
            self.motor_combos.append(combo)
        motor_group.setLayout(motor_layout)
        main_layout.addWidget(motor_group)

        # ---- 状态显示区 ----
        status_group = QGroupBox("实时状态 (自动刷新)")
        status_layout = QVBoxLayout()
        self.te_status = QTextEdit()
        self.te_status.setReadOnly(True)
        status_layout.addWidget(self.te_status)
        status_group.setLayout(status_layout)
        main_layout.addWidget(status_group)

        # ---- HELP 按钮 ----
        self.btn_help = QPushButton("发送 HELP 查看指令")
        self.btn_help.clicked.connect(lambda: self.send_raw("HELP"))
        main_layout.addWidget(self.btn_help)

    # ---- 串口管理 ----
    def refresh_ports(self):
        self.cb_port.clear()
        ports = serial.tools.list_ports.comports()
        for p in ports:
            self.cb_port.addItem(p.device)

    def toggle_serial(self, checked):
        if checked:
            try:
                port = self.cb_port.currentText()
                baud = int(self.cb_baud.currentText())
                self.ser = serial.Serial(port, baud, timeout=0.1)
                self.btn_open.setText("关闭串口")
                self.timer.start(500)  # 每0.5秒查询一次STATUS
            except Exception as e:
                QMessageBox.critical(self, "错误", f"无法打开串口: {e}")
                self.btn_open.setChecked(False)
        else:
            if self.ser and self.ser.is_open:
                self.timer.stop()
                self.ser.close()
            self.btn_open.setText("打开串口")

    def send_raw(self, text):
        if not self.ser or not self.ser.is_open:
            QMessageBox.warning(self, "警告", "请先打开串口")
            return
        try:
            self.ser.write((text + "\r\n").encode())
        except Exception as e:
            QMessageBox.critical(self, "发送失败", str(e))

    def send_command(self, cmd_type):
        if cmd_type == "MOVE":
            axis = self.cb_axis_move.currentText()
            pos = self.le_pos_move.text()
            self.send_raw(f"MOVE {axis} {pos}")
        elif cmd_type == "SPEED":
            acc = self.le_accel.text()
            rpm = self.le_rpm.text()
            self.send_raw(f"SPEED {acc} {rpm}")
        elif cmd_type == "MOVE_E1":
            axis = self.cb_axis_e1.currentText()
            dir_val = self.cb_dir.currentText()[0]  # '0' or '1'
            acc = self.le_accel_e1.text()
            speed = self.le_speed_e1.text()
            pos = self.le_pos_e1.text()
            self.send_raw(f"MOVE_E1 {axis} {dir_val} {acc} {speed} {pos}")

    def on_relay_changed(self, num, state):
        val = 1 if state == Qt.Checked else 0
        self.send_raw(f"REL {num} {val}")

    def on_servo_changed(self, num, value):
        self.send_raw(f"SERVO {num} {value}")

    def on_motor_changed(self, motor, index):
        dir_map = {0: 0, 1: 1, 2: -1}
        self.send_raw(f"MOTOR {motor} {dir_map[index]}")

    def update_status(self):
        if not self.ser or not self.ser.is_open:
            return
        # 清空缓冲区防止堆积
        self.ser.reset_input_buffer()
        self.send_raw("STATUS")
        # 等待应答
        line = self.ser.readline().decode(errors='ignore').strip()
        if line:
            self.te_status.clear()
            self.te_status.append(line)
            # 可选解析并更新控件状态，但避免死循环，此处只显示

    def closeEvent(self, event):
        if self.ser and self.ser.is_open:
            self.ser.close()
        event.accept()

if __name__ == "__main__":
    app = QApplication(sys.argv)
    win = MotorControlApp()
    win.show()
    sys.exit(app.exec_())