from maix import camera, display, app, time, nn, touchscreen, image, app
from maix import uart, pinmap
import math
import servo

#串口初始化
device = "/dev/ttyS0"
serial0 = uart.UART(device, 115200)

# 硬件参数配置
INIT_POS_X = 90       # 水平舵机初始角度（单位：度）
INIT_POS_Y = 90       # 垂直舵机初始角度
FILTER_FACTOR = 0.17  # 一阶滞后滤波系数（平滑系数）

# 模型初始化
model_path = "/root/models/nanotrack.mud"
tracker = nn.NanoTrack(model_path)
print(f"Load NanoTrack model {model_path} success")

# 外设初始化
disp = display.Display()
touch = touchscreen.TouchScreen()
cam = camera.Camera(disp.width(), disp.height(), tracker.input_format())
print("Open camera success")

# 舵机初始化
servo_x = servo.Servo(6, INIT_POS_X)  # GPIO6-水平舵机
servo_y = servo.Servo(7, INIT_POS_Y)  # GPIO7-垂直舵机

# 控制变量
target_x_pos = INIT_POS_X  # 未经滤波的目标角度
target_y_pos = INIT_POS_Y
current_x_pos = INIT_POS_X  # 滤波后的实际角度
current_y_pos = INIT_POS_Y

last_err_x_pos = 0  # 上一次水平误差
last_err_y_pos = 0  # 上一次垂直误差

# 界面参数
image_width = disp.width()
image_height = disp.height()
status = 0          # 0:选择目标 1:跟踪模式
pressing = False    # 触摸状态
target = nn.Object()
btn_str = "Select"
font_size = image.string_size(btn_str)
img_back = image.load("/maixapp/share/icon/ret.png")
back_rect = [0, 0, img_back.width(), img_back.height()]

def is_in_button(x, y, btn_pos):
    """判断坐标是否在按钮区域内"""
    return (x > btn_pos[0] and x < btn_pos[0] + btn_pos[2] 
            and y > btn_pos[1] and y < btn_pos[1] + btn_pos[3])

while not app.need_exit():
    img = cam.read()
    touch_status = touch.read()
    
    # 状态0：目标选择模式
    if status == 0:
        if touch_status[2]:
            if not pressing:
                target.x = touch_status[0]
                target.y = touch_status[1]
                print("Start select")
            pressing = True
        else:
            if pressing:
                target.w = touch_status[0] - target.x
                target.h = touch_status[1] - target.y
                if target.w > 0 and target.h > 0:
                    tracker.init(img, target.x, target.y, target.w, target.h)
                    status = 1
            pressing = False
        
        if pressing:
            img.draw_string(2, img.height() - font_size[1] * 2, 
                          "Select and release to complete",
                          image.Color.from_rgb(255, 0, 0),  # 颜色参数
                          1.5)  # 缩放参数
            img.draw_rect(target.x, target.y, 
                         touch_status[0] - target.x,
                         touch_status[1] - target.y,
                         image.Color.from_rgb(255, 0, 0), 3)
        else:
            img.draw_string(2, img.height() - font_size[1] * 2,
                          "Select target on screen",
                          image.Color.from_rgb(255, 0, 0),  # 颜色参数
                          1.5)  # 缩放参数
    
    # 状态1：跟踪模式
    else:
        # 触摸按钮处理
        if touch_status[2]:
            pressing = True
        else:
            if pressing and is_in_button(touch_status[0], touch_status[1], 
                                       [disp.width() - 100, disp.height() - 60, 100, 60]):
                status = 0
                print("返回目标选择模式")
            pressing = False
        
        # 执行跟踪
        r = tracker.track(img)
        center_x = r.x + r.w // 2
        center_y = r.y + r.h // 2

        # 显示识别概率（新增部分）
        score_text = f"{r.score*100:.1f}%"
        img.draw_string(
            r.x + 5,                # X坐标
            r.y - font_size[1] - 2, # Y坐标
            score_text,
            image.Color.from_rgb(0, 255, 0), # 亮绿色
            1.3
        )

        #串口输出坐标
        a="${},{}*".format(r.x,r.y)
        serial0.write(a.encode())

        # 误差计算
        raw_err_x = image_width/2 - center_x
        raw_err_y = image_height/2 - center_y

        # 水平PID控制
        delta_x_pos = 0.2*(raw_err_x - last_err_x_pos) + 0.03*raw_err_x
        last_err_x_pos = raw_err_x
        target_x_pos += delta_x_pos

        # 垂直PID控制
        delta_y_pos = -0.2*(raw_err_y - last_err_y_pos) - 0.03*raw_err_y
        last_err_y_pos = raw_err_y
        target_y_pos += delta_y_pos

        # 舵机输出滤波
        current_x_pos = FILTER_FACTOR * target_x_pos + (1 - FILTER_FACTOR) * current_x_pos
        current_y_pos = FILTER_FACTOR * target_y_pos + (1 - FILTER_FACTOR) * current_y_pos

        # 驱动舵机
        servo_x.angle(current_x_pos)
        servo_y.angle(current_y_pos)

        # 绘制跟踪框和按钮
        img.draw_rect(r.x, r.y, r.w, r.h, image.Color.from_rgb(255, 0, 0), 4)
        img.draw_rect(disp.width() - 100, disp.height() - 60, 100, 60, 
                     image.Color.from_rgb(255, 255, 255), 4)
        img.draw_string(disp.width() - 100 + (100 - font_size[0]) // 2, 
                      disp.height() - 60 + (60 - font_size[1]) // 2, 
                      btn_str, 
                      image.Color.from_rgb(255, 255, 255), 1)
    
    # 退出按钮检测
    if touch_status[2] and is_in_button(touch_status[0], touch_status[1], back_rect):
        app.set_exit_flag(True)
    
    # 显示处理
    img.draw_image(0, 0, img_back)
    disp.show(img)

# 退出清理
servo_x.angle(INIT_POS_X)  # 复位水平舵机
servo_y.angle(INIT_POS_Y)  # 复位垂直舵机
print("程序正常退出")