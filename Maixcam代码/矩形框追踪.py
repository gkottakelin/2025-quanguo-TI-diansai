# 导入必要的模块
from maix import image, camera, display, time, touchscreen, app
import math

# ------------------ 配置与常量定义（集中管理可配置项） ------------------

# 屏幕与摄像头参数
SCREEN_WIDTH, SCREEN_HEIGHT = 320, 240
CAMERA_RESOLUTION = (SCREEN_WIDTH, SCREEN_HEIGHT)

# LAB 参数范围常量（避免硬编码，统一维护）
PARAM_RANGES = {
    "L_min": (0, 100),    # L 通道范围
    "L_max": (0, 100),
    "A_min": (-128, 127), # A/B 通道范围
    "A_max": (-128, 127),
    "B_min": (-128, 127),
    "B_max": (-128, 127)
}

# 其他常量
MIN_RECT_AREA = 10000 # 矩形最小有效面积，用于过滤干扰
ADJUST_STEP = 2      # 参数调整步长
BUTTON_MARGIN_X = 4  # 按钮水平边距
BUTTON_MARGIN_Y = 4  # 按钮垂直边距

# ------------------ 核心类定义（封装状态与方法） ------------------

class VisionTrackerConfig:
    def __init__(self): # 初始化硬件
        self.cam = camera.Camera(*CAMERA_RESOLUTION)
        self.disp = display.Display()
        self.ts = touchscreen.TouchScreen()

        # 状态变量
        # 注意：为了识别黑色胶带，L通道的初始值应设为较低范围
        self.lab_params = {
            "L_min": 0, "L_max": 20,
            "A_min": -20, "A_max": 20,
            "B_min": -20, "B_max": 20
        }
        self.in_binary_mode = False  # 二值化显示模式
        self.exit_flag = False       # 二值化显示模式
        self.selected_param = None   # 当前选中参数
        self.ui_img = image.Image(SCREEN_WIDTH, SCREEN_HEIGHT)  # UI背景

        # 按钮位置存储（key: 按钮标签, value: [x, y, w, h]）
        self.buttons = {
            "exit": None,
            "binary": None,
            "params": {}  # 存储参数按钮: {label: pos}
        }

        # 初始化UI
        self._init_ui()

    def _init_ui(self):
        """初始化UI界面（绘制背景与按钮）"""
        # 绘制白色背景
        self.ui_img.draw_rect(0, 0, self.ui_img.width(), self.ui_img.height(), image.COLOR_WHITE)

        # 绘制退出按钮（右上角）
        exit_label = "< Exit"
        self.buttons["exit"] = self._draw_button(exit_label,
                                                x=SCREEN_WIDTH - self._get_button_width(exit_label),
                                                y=0)

        # 绘制二值化切换按钮（顶部中间）
        binary_label = "< Binary"
        btn_width = self._get_button_width(binary_label)
        self.buttons["binary"] = self._draw_button(binary_label,
                                                  x=(SCREEN_WIDTH - btn_width) // 2,
                                                  y=0)

        # 绘制参数调整按钮（左侧垂直排列）
        param_labels = ["<L_min", "<L_max", "<A_min", "<A_max", "<B_min", "<B_max"]
        y_offset = 0  # 垂直偏移量
        for label in param_labels:
            self.buttons["params"][label] = self._draw_button(label, x=0, y=y_offset)
            y_offset += self.buttons["params"][label][3]

    def _get_text_size(self, text):
        return image.string_size(text)

    def _get_button_width(self, text):
        text_w, _ = self._get_text_size(text)
        return 2 * BUTTON_MARGIN_X + text_w

    def _get_button_height(self, text):
        _, text_h = self._get_text_size(text)
        return 2 * BUTTON_MARGIN_Y + text_h

    def _draw_button(self, text, x, y):
        text_w, text_h = self._get_text_size(text)
        btn_w = self._get_button_width(text)
        btn_h = self._get_button_height(text)
        self.ui_img.draw_rect(x, y, btn_w, btn_h, image.COLOR_WHITE, 2)
        self.ui_img.draw_string(x + BUTTON_MARGIN_X, y + BUTTON_MARGIN_Y,
                               text, image.COLOR_WHITE)
        return [x, y, btn_w, btn_h]

    def _is_touch_in_button(self, x, y, btn_pos):
        btn_x, btn_y, btn_w, btn_h = btn_pos
        return (btn_x < x < btn_x + btn_w) and (btn_y < y < btn_y + btn_h)

    def _update_ui_status(self, img):
        status_y = sum(btn[3] for btn in self.buttons["params"].values()) + 10
        img.draw_rect(0, status_y, SCREEN_WIDTH, SCREEN_HEIGHT - status_y, image.COLOR_WHITE)
        for i, (param, value) in enumerate(self.lab_params.items()):
            color = image.COLOR_RED if param == self.selected_param else image.COLOR_BLACK
            img.draw_string(10, status_y + i * 15, f"{param}: {value}", color)
        mode_text = "Binary: ON" if self.in_binary_mode else "Binary: OFF"
        img.draw_string(SCREEN_WIDTH - 100, status_y, mode_text, image.COLOR_BLACK)

    def _handle_touch(self, x, y):
        if self._is_touch_in_button(x, y, self.buttons["exit"]):
            self.exit_flag = True
            return
        if self._is_touch_in_button(x, y, self.buttons["binary"]):
            self.in_binary_mode = not self.in_binary_mode
            print(f"Binary mode: {'ON' if self.in_binary_mode else 'OFF'}")
            return
        for label, btn_pos in self.buttons["params"].items():
            if self._is_touch_in_button(x, y, btn_pos):
                self.selected_param = label[1:]
                print(f"Selected param: {self.selected_param}")
                return
        if x > SCREEN_WIDTH / 2 and self.selected_param:
            self._adjust_param(y)

    def _adjust_param(self, touch_y):
        param = self.selected_param
        min_val, max_val = PARAM_RANGES[param]
        if touch_y < SCREEN_HEIGHT / 2:
            new_val = self.lab_params[param] + ADJUST_STEP
        else:
            new_val = self.lab_params[param] - ADJUST_STEP
        self.lab_params[param] = max(min_val, min(new_val, max_val))
        print(f"{param} = {self.lab_params[param]}")

    def run_threshold_adjust(self):
        print("Threshold adjustment mode:")
        print(" - Tap '< Binary' to toggle binary view.")
        print(" - Tap '< Exit' to finish adjustment.")
        print(" - Tap a parameter button to select it, then tap on the right side of the screen to adjust its value.")

        max_btn_width = max(btn[2] for btn in self.buttons["params"].values())
        top_btn_height = max(self.buttons["exit"][3], self.buttons["binary"][3])
        binary_area = {
            "x": max_btn_width + 5,
            "y": top_btn_height + 5,
            "w": SCREEN_WIDTH - max_btn_width - 10,
            "h": SCREEN_HEIGHT - top_btn_height - 10
        }

        while not self.exit_flag:
            img = self.cam.read()
            original_img = img.copy()
            img.draw_image(0, 0, self.ui_img)

            current_threshold = (
                self.lab_params["L_min"], self.lab_params["L_max"],
                self.lab_params["A_min"], self.lab_params["A_max"],
                self.lab_params["B_min"], self.lab_params["B_max"]
            )
            if self.in_binary_mode:
                crop = original_img.crop(
                    binary_area["x"], binary_area["y"],
                    binary_area["w"], binary_area["h"]
                )
                crop.binary([current_threshold])
                img.draw_image(binary_area["x"], binary_area["y"], crop)
                img.draw_rect(binary_area["x"], binary_area["y"],
                             binary_area["w"], binary_area["h"],
                             image.COLOR_RED, 1)

            touch_x, touch_y, pressed = self.ts.read()
            if pressed:
                adjusted_x, adjusted_y = image.resize_map_pos_reverse(
                    SCREEN_WIDTH, SCREEN_HEIGHT,
                    self.disp.width(), self.disp.height(),
                    image.Fit.FIT_CONTAIN, touch_x, touch_y
                )
                self._handle_touch(adjusted_x, adjusted_y)

            self._update_ui_status(img)
            self.disp.show(img)

        return current_threshold

    def run_rectangle_tracking(self, threshold):
        """
        运行矩形追踪模式。
        该函数会持续寻找视野中最大的矩形，计算其中心点，并进行可视化。
        """
        print("\nStarting rectangle tracking mode...")
        while app.running():
            img = self.cam.read()
            
            # -- FIX START --
            # 1. 保存一份原始彩色图像用于最终显示
            original_img_for_display = img.copy()

            # 2. 对图像进行二值化处理，find_rects需要作用于二值图
            img.binary([threshold])
            
            # 3. 在二值化图像上寻找矩形，不再需要传入错误的参数
            rects = img.find_rects()
            # -- FIX END --
            
            # 如果找到了矩形
            if rects:
                largest_rect = None
                max_area = 0
                
                # 遍历所有找到的矩形，筛选出面积最大的一个
                for r in rects:
                    # 使用矩形的外接框面积作为筛选依据
                    area = r.w() * r.h()
                    if area > max_area:
                        max_area = area
                        largest_rect = r
                
                # 如果最大的矩形有效且面积足够大（过滤掉噪声）
                if largest_rect and max_area > MIN_RECT_AREA:
                    # 获取矩形的四个角点
                    corners = largest_rect.corners() # 返回一个包含4个(x, y)元组的列表
                    
                    # 在原始彩色图像上绘制矩形的四条边
                    for i in range(4):
                        p1 = corners[i]
                        p2 = corners[(i + 1) % 4] # 连接到下一个角点，实现闭环
                        original_img_for_display.draw_line(p1[0], p1[1], p2[0], p2[1], color=image.COLOR_GREEN, thickness=2)

                    # 通过对四个角点坐标求平均，计算精确的几何中心
                    center_x = sum(p[0] for p in corners) // 4
                    center_y = sum(p[1] for p in corners) // 4

                    # 在原始彩色图像上绘制中心点的红色十字
                    original_img_for_display.draw_cross(center_x, center_y, color=image.COLOR_RED, size=10, thickness=2)
                    
                    # 在终端打印中心点坐标
                    print(f"Rectangle Center: ({center_x}, {center_y})")

            # 将绘制好标记的原始彩色图像显示在屏幕上
            self.disp.show(original_img_for_display)

# ------------------ 主程序入口 ------------------

if __name__ == "__main__":
    # 初始化配置对象
    tracker = VisionTrackerConfig()
    
    # 运行阈值调整界面，获取最终用于识别黑色胶带的阈值
    final_threshold = tracker.run_threshold_adjust()

    # 打印最终确定的阈值
    print("\nAdjustment complete! Final threshold:")
    print(f"L: {final_threshold[0]}~{final_threshold[1]}")
    print(f"A: {final_threshold[2]}~{final_threshold[3]}")
    print(f"B: {final_threshold[4]}~{final_threshold[5]}")

    # 使用最终的阈值，进入矩形追踪模式
    tracker.run_rectangle_tracking(final_threshold)
