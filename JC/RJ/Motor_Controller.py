import sys
import time
import serial
import serial.tools.list_ports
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
        self.status_timer = QTimer()
        self.status_timer.timeout.connect(self.update_status)
        self.status_timer.setInterval(500)  # 自动刷新状态

        # 往返运动定时器
        self.move_timer = QTimer()
        self.move_timer.timeout.connect(self.execute_reciprocating_move)

        # 电机往返状态记录：0-去位置A，1-去位置B
        self.motor1_state = 0   # 闭环电机
        self.motor2_state = 0   # 开环电机2
        self.motor3_state = 0   # 开环电机3
        # 舵机当前角度索引
        self.servo1_idx = 0     # 舵机1的三个角度循环索引
        self.servo2_state = 0   # 0-角度A，1-角度B
        self.servo3_state = 0

        self.init_ui()
        self.refresh_ports()

    def init_ui(self):
        central = QWidget()
        self.setCentralWidget(central)
        main_layout = QVBoxLayout(central)

        # ==================== 串口设置 ====================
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

        # ==================== 步进电机独立控制（保留） ====================
        stepper_group = QGroupBox("步进电机单独控制")
        stepper_layout = QGridLayout()

        stepper_layout.addWidget(QLabel("闭环移动 (轴1)"), 0, 0)
        self.cb_axis_move = QComboBox()
        self.cb_axis_move.addItems(["1"])
        self.le_pos_move = QLineEdit("51200")
        self.btn_move = QPushButton("MOVE")
        self.btn_move.clicked.connect(lambda: self.send_command("MOVE"))
        stepper_layout.addWidget(self.cb_axis_move, 0, 1)
        stepper_layout.addWidget(self.le_pos_move, 0, 2)
        stepper_layout.addWidget(self.btn_move, 0, 3)

        stepper_layout.addWidget(QLabel("开环移动 (轴2/3)"), 1, 0)
        self.cb_axis_e1 = QComboBox()
        self.cb_axis_e1.addItems(["2", "3"])
        self.cb_dir = QComboBox()
        self.cb_dir.addItems(["0(正转)", "1(反转)"])
        self.le_accel_e1 = QLineEdit("10")
        self.le_speed_e1 = QLineEdit("150")
        self.le_pos_e1 = QLineEdit("51200")
        self.btn_move_e1 = QPushButton("MOVE_E1")
        self.btn_move_e1.clicked.connect(lambda: self.send_command("MOVE_E1"))
        stepper_layout.addWidget(self.cb_axis_e1, 1, 1)
        stepper_layout.addWidget(self.cb_dir, 1, 2)
        stepper_layout.addWidget(self.le_accel_e1, 1, 3)
        stepper_layout.addWidget(self.le_speed_e1, 1, 4)
        stepper_layout.addWidget(self.le_pos_e1, 1, 5)
        stepper_layout.addWidget(self.btn_move_e1, 1, 6)

        stepper_group.setLayout(stepper_layout)
        main_layout.addWidget(stepper_group)

        # ==================== 一键继电器 ====================
        relay_quick_group = QGroupBox("继电器快捷操作")
        relay_quick_layout = QHBoxLayout()
        self.btn_relay_all_on = QPushButton("一键开启全部继电器")
        self.btn_relay_all_on.clicked.connect(self.quick_relay_all_on)
        self.btn_relay_all_off = QPushButton("一键关闭全部继电器")
        self.btn_relay_all_off.clicked.connect(self.quick_relay_all_off)
        relay_quick_layout.addWidget(self.btn_relay_all_on)
        relay_quick_layout.addWidget(self.btn_relay_all_off)
        relay_quick_group.setLayout(relay_quick_layout)
        main_layout.addWidget(relay_quick_group)

        # ==================== 继电器独立控制 ====================
        relay_group = QGroupBox("继电器独立控制")
        relay_layout = QHBoxLayout()
        self.relay_checks = []
        for i in range(1, 9):
            cb = QCheckBox(f"继电器{i}")
            cb.stateChanged.connect(lambda state, idx=i: self.on_relay_changed(idx, state))
            relay_layout.addWidget(cb)
            self.relay_checks.append(cb)
        relay_group.setLayout(relay_layout)
        main_layout.addWidget(relay_group)

        # ==================== 舵机独立控制（滑块） ====================
        servo_group = QGroupBox("舵机独立控制 (拖动滑块)")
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

        # ==================== 直流电机独立控制 ====================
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

        # ==================== 往返运动控制（核心新增） ====================
        recip_group = QGroupBox("往返运动控制")
        recip_layout = QGridLayout()

        # ---- 步进电机1 (闭环) ----
        recip_layout.addWidget(QLabel("电机1 (闭环,轴1)"), 0, 0)
        self.m1_posA = QLineEdit("0")
        self.m1_posB = QLineEdit("51200")
        self.m1_enable = QCheckBox("启用")
        self.m1_enable.setChecked(False)
        recip_layout.addWidget(QLabel("位置A:"), 0, 1)
        recip_layout.addWidget(self.m1_posA, 0, 2)
        recip_layout.addWidget(QLabel("位置B:"), 0, 3)
        recip_layout.addWidget(self.m1_posB, 0, 4)
        recip_layout.addWidget(self.m1_enable, 0, 5)

        # ---- 步进电机2 (开环) ----
        recip_layout.addWidget(QLabel("电机2 (开环,轴2)"), 1, 0)
        self.m2_posA = QLineEdit("0")
        self.m2_posB = QLineEdit("51200")
        self.m2_enable = QCheckBox("启用")
        self.m2_enable.setChecked(False)
        recip_layout.addWidget(QLabel("位置A:"), 1, 1)
        recip_layout.addWidget(self.m2_posA, 1, 2)
        recip_layout.addWidget(QLabel("位置B:"), 1, 3)
        recip_layout.addWidget(self.m2_posB, 1, 4)
        recip_layout.addWidget(self.m2_enable, 1, 5)

        # ---- 步进电机3 (开环) ----
        recip_layout.addWidget(QLabel("电机3 (开环,轴3)"), 2, 0)
        self.m3_posA = QLineEdit("0")
        self.m3_posB = QLineEdit("51200")
        self.m3_enable = QCheckBox("启用")
        self.m3_enable.setChecked(False)
        recip_layout.addWidget(QLabel("位置A:"), 2, 1)
        recip_layout.addWidget(self.m3_posA, 2, 2)
        recip_layout.addWidget(QLabel("位置B:"), 2, 3)
        recip_layout.addWidget(self.m3_posB, 2, 4)
        recip_layout.addWidget(self.m3_enable, 2, 5)

        # ---- 舵机1 (三个角度循环) ----
        recip_layout.addWidget(QLabel("舵机1 (三角度循环)"), 3, 0)
        self.s1_ang1 = QLineEdit("0")
        self.s1_ang2 = QLineEdit("90")
        self.s1_ang3 = QLineEdit("180")
        self.s1_enable = QCheckBox("启用")
        self.s1_enable.setChecked(False)
        recip_layout.addWidget(QLabel("角1:"), 3, 1)
        recip_layout.addWidget(self.s1_ang1, 3, 2)
        recip_layout.addWidget(QLabel("角2:"), 3, 3)
        recip_layout.addWidget(self.s1_ang2, 3, 4)
        recip_layout.addWidget(QLabel("角3:"), 3, 5)
        recip_layout.addWidget(self.s1_ang3, 3, 6)
        recip_layout.addWidget(self.s1_enable, 3, 7)

        # ---- 舵机2 (两个角度切换) ----
        recip_layout.addWidget(QLabel("舵机2 (两角度)"), 4, 0)
        self.s2_angA = QLineEdit("45")
        self.s2_angB = QLineEdit("135")
        self.s2_enable = QCheckBox("启用")
        self.s2_enable.setChecked(False)
        recip_layout.addWidget(QLabel("角A:"), 4, 1)
        recip_layout.addWidget(self.s2_angA, 4, 2)
        recip_layout.addWidget(QLabel("角B:"), 4, 3)
        recip_layout.addWidget(self.s2_angB, 4, 4)
        recip_layout.addWidget(self.s2_enable, 4, 5)

        # ---- 舵机3 (两个角度切换) ----
        recip_layout.addWidget(QLabel("舵机3 (两角度)"), 5, 0)
        self.s3_angA = QLineEdit("30")
        self.s3_angB = QLineEdit("150")
        self.s3_enable = QCheckBox("启用")
        self.s3_enable.setChecked(False)
        recip_layout.addWidget(QLabel("角A:"), 5, 1)
        recip_layout.addWidget(self.s3_angA, 5, 2)
        recip_layout.addWidget(QLabel("角B:"), 5, 3)
        recip_layout.addWidget(self.s3_angB, 5, 4)
        recip_layout.addWidget(self.s3_enable, 5, 5)

        # ---- 控制按钮 ----
        self.btn_start_recip = QPushButton("▶ 开始往返运动")
        self.btn_stop_recip = QPushButton("■ 停止往返运动")
        self.btn_start_recip.clicked.connect(self.start_reciprocating)
        self.btn_stop_recip.clicked.connect(self.stop_reciprocating)
        recip_layout.addWidget(self.btn_start_recip, 6, 0, 1, 3)
        recip_layout.addWidget(self.btn_stop_recip, 6, 3, 1, 3)

        # 往返间隔设置
        recip_layout.addWidget(QLabel("往返间隔(ms):"), 7, 0)
        self.le_interval = QLineEdit("1000")
        recip_layout.addWidget(self.le_interval, 7, 1)

        recip_group.setLayout(recip_layout)
        main_layout.addWidget(recip_group)

        # ==================== 状态显示 ====================
        status_group = QGroupBox("实时状态 (自动刷新)")
        status_layout = QVBoxLayout()
        self.te_status = QTextEdit()
        self.te_status.setReadOnly(True)
        status_layout.addWidget(self.te_status)
        status_group.setLayout(status_layout)
        main_layout.addWidget(status_group)

        # HELP按钮
        self.btn_help = QPushButton("发送 HELP 查看指令")
        self.btn_help.clicked.connect(lambda: self.send_raw("HELP"))
        main_layout.addWidget(self.btn_help)

    # ---------- 串口管理 ----------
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
                self.status_timer.start()
            except Exception as e:
                QMessageBox.critical(self, "错误", f"无法打开串口: {e}")
                self.btn_open.setChecked(False)
        else:
            if self.ser and self.ser.is_open:
                self.status_timer.stop()
                self.move_timer.stop()
                self.ser.close()
            self.btn_open.setText("打开串口")

    def send_raw(self, text):
        if not self.ser or not self.ser.is_open:
            QMessageBox.warning(self, "警告", "请先打开串口")
            return
        try:
            self.ser.write((text + "\r\n").encode())
            time.sleep(0.01)  # 小延时保证发送
        except Exception as e:
            QMessageBox.critical(self, "发送失败", str(e))

    def send_command(self, cmd_type):
        if cmd_type == "MOVE":
            axis = self.cb_axis_move.currentText()
            pos = self.le_pos_move.text()
            self.send_raw(f"MOVE {axis} {pos}")
        elif cmd_type == "MOVE_E1":
            axis = self.cb_axis_e1.currentText()
            dir_val = self.cb_dir.currentText()[0]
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

    # ---------- 一键继电器 ----------
    def quick_relay_all_on(self):
        for i in range(1, 9):
            self.send_raw(f"REL {i} 1")
        for cb in self.relay_checks:
            cb.blockSignals(True)
            cb.setChecked(True)
            cb.blockSignals(False)

    def quick_relay_all_off(self):
        for i in range(1, 9):
            self.send_raw(f"REL {i} 0")
        for cb in self.relay_checks:
            cb.blockSignals(True)
            cb.setChecked(False)
            cb.blockSignals(False)

    # ---------- 状态刷新 ----------
    def update_status(self):
        if not self.ser or not self.ser.is_open:
            return
        self.ser.reset_input_buffer()
        self.send_raw("STATUS")
        line = self.ser.readline().decode(errors='ignore').strip()
        if line:
            self.te_status.clear()
            self.te_status.append(line)

    # ---------- 往返运动控制 ----------
    def start_reciprocating(self):
        if not self.ser or not self.ser.is_open:
            QMessageBox.warning(self, "警告", "请先打开串口")
            return
        try:
            interval = int(self.le_interval.text())
            if interval < 100:
                interval = 100
        except:
            interval = 1000
        self.move_timer.start(interval)
        # 初始化状态：第一次运动目标设为位置B（高位置），让电机先去远点
        self.motor1_state = 1
        self.motor2_state = 1
        self.motor3_state = 1
        self.servo1_idx = 0
        self.servo2_state = 1
        self.servo3_state = 1
        # 立即触发一次
        self.execute_reciprocating_move()

    def stop_reciprocating(self):
        self.move_timer.stop()

    def execute_reciprocating_move(self):
        accel = "10"
        speed = "150"

        # ----- 电机1 (闭环) -----
        if self.m1_enable.isChecked():
            posA = self.m1_posA.text()
            posB = self.m1_posB.text()
            if self.motor1_state == 0:
                target = posA
            else:
                target = posB
            self.send_raw(f"MOVE 1 {target}")
            self.motor1_state ^= 1  # 切换状态

        # ----- 电机2 (开环) -----
        if self.m2_enable.isChecked():
            posA = int(self.m2_posA.text())
            posB = int(self.m2_posB.text())
            if posA > posB:
                posA, posB = posB, posA  # 确保A<B
            if self.motor2_state == 0:  # 去A，方向1（反转）
                self.send_raw(f"MOVE_E1 2 1 {accel} {speed} {posA}")
            else:                      # 去B，方向0（正转）
                self.send_raw(f"MOVE_E1 2 0 {accel} {speed} {posB}")
            self.motor2_state ^= 1

        # ----- 电机3 (开环) -----
        if self.m3_enable.isChecked():
            posA = int(self.m3_posA.text())
            posB = int(self.m3_posB.text())
            if posA > posB:
                posA, posB = posB, posA
            if self.motor3_state == 0:
                self.send_raw(f"MOVE_E1 3 1 {accel} {speed} {posA}")
            else:
                self.send_raw(f"MOVE_E1 3 0 {accel} {speed} {posB}")
            self.motor3_state ^= 1

        # ----- 舵机1 (三个角度循环) -----
        if self.s1_enable.isChecked():
            angles = [self.s1_ang1.text(), self.s1_ang2.text(), self.s1_ang3.text()]
            self.send_raw(f"SERVO 1 {angles[self.servo1_idx]}")
            self.servo1_idx = (self.servo1_idx + 1) % 3

        # ----- 舵机2 (两角度切换) -----
        if self.s2_enable.isChecked():
            if self.servo2_state == 0:
                self.send_raw(f"SERVO 2 {self.s2_angA.text()}")
            else:
                self.send_raw(f"SERVO 2 {self.s2_angB.text()}")
            self.servo2_state ^= 1

        # ----- 舵机3 (两角度切换) -----
        if self.s3_enable.isChecked():
            if self.servo3_state == 0:
                self.send_raw(f"SERVO 3 {self.s3_angA.text()}")
            else:
                self.send_raw(f"SERVO 3 {self.s3_angB.text()}")
            self.servo3_state ^= 1

    def closeEvent(self, event):
        self.move_timer.stop()
        self.status_timer.stop()
        if self.ser and self.ser.is_open:
            self.ser.close()
        event.accept()

if __name__ == "__main__":
    app = QApplication(sys.argv)
    win = MotorControlApp()
    win.show()
    sys.exit(app.exec_())