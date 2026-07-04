# 导入必要的模块
from maix import image, camera, display, time, touchscreen, app, uart
import math

# ------------------ 配置与常量定义（集中管理可配置项） ------------------

# 屏幕与摄像头参数
SCREEN_WIDTH, SCREEN_HEIGHT = 320, 240
CAMERA_RESOLUTION = (SCREEN_WIDTH, SCREEN_HEIGHT)

# HSV 参数范围常量 (H: 0-100, S: 0-100, V: 0-100 for MaixPy)
PARAM_RANGES = {
    "H_min": (0, 100), "H_max": (0, 100),
    "S_min": (0, 100), "S_max": (0, 100),
    "V_min": (0, 100), "V_max": (0, 100),
}

# 串口通信常量
device = "/dev/ttyS0"
serial0 = uart.UART(device, 115200)

# 其他常量
MIN_AREA = 1000 # 目标矩形/色块的最小有效面积
ADJUST_STEP = 2
BUTTON_MARGIN_X = 4
BUTTON_MARGIN_Y = 4

# ------------------ 核心类定义（封装状态与方法） ------------------

class VisionTrackerConfig:
    def __init__(self):
        self.cam = camera.Camera(*CAMERA_RESOLUTION)
        self.disp = display.Display()
        self.ts = touchscreen.TouchScreen()

        # 状态变量
        # 识别黑色的 HSV 默认阈值
        self.hsv_params = {
            "H_min": 0, "H_max": 100,
            "S_min": 0, "S_max": 100,
            "V_min": 0, "V_max": 15, # 关键是V(明度)要低
        }
        self.in_binary_mode = False # 二值化显示模式
        self.exit_flag = False      # 退出标志
        self.selected_param = None  # 当前选中参数
        self.ui_img = image.Image(SCREEN_WIDTH, SCREEN_HEIGHT) # UI背景
        # 按钮位置存储
        self.buttons = {"exit": None, "binary": None, "params": {}}
        self._init_ui() # 初始化UI

    def _init_ui(self):
        """初始化UI界面（绘制背景与按钮）"""
        # 绘制白色背景
        self.ui_img.draw_rect(0, 0, self.ui_img.width(), self.ui_img.height(), image.COLOR_WHITE)

        # 绘制退出按钮（右上角）
        exit_label = "< Exit"
        self.buttons["exit"] = self._draw_button(exit_label, x=SCREEN_WIDTH - self._get_button_width(exit_label), y=0)

        # 绘制二值化切换按钮（顶部中间）
        binary_label = "< Binary"
        btn_width = self._get_button_width(binary_label)
        self.buttons["binary"] = self._draw_button(binary_label, x=(SCREEN_WIDTH - btn_width) // 2, y=0)

        # 绘制参数调整按钮（左侧垂直排列）
        param_labels = ["<H_min", "<H_max", "<S_min", "<S_max", "<V_min", "<V_max"]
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
        self.ui_img.draw_string(x + BUTTON_MARGIN_X, y + BUTTON_MARGIN_Y, text, image.COLOR_WHITE)
        return [x, y, btn_w, btn_h]

    def _is_touch_in_button(self, x, y, btn_pos):
        btn_x, btn_y, btn_w, btn_h = btn_pos
        return (btn_x < x < btn_x + btn_w) and (btn_y < y < btn_y + btn_h)

    def _update_ui_status(self, img):
        status_y = sum(btn[3] for btn in self.buttons["params"].values()) + 10
        img.draw_rect(0, status_y, SCREEN_WIDTH, SCREEN_HEIGHT - status_y, image.COLOR_WHITE)
        for i, (param, value) in enumerate(self.hsv_params.items()):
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
            return
        for label, btn_pos in self.buttons["params"].items():
            if self._is_touch_in_button(x, y, btn_pos):
                self.selected_param = label[1:]
                return
        if x > SCREEN_WIDTH / 2 and self.selected_param:
            self._adjust_param(y)

    def _adjust_param(self, touch_y):
        param = self.selected_param
        min_val, max_val = PARAM_RANGES[param]
        if touch_y < SCREEN_HEIGHT / 2:
            new_val = self.hsv_params[param] + ADJUST_STEP
        else:
            new_val = self.hsv_params[param] - ADJUST_STEP
        self.hsv_params[param] = max(min_val, min(new_val, max_val))

    def run_threshold_adjust(self):
        max_btn_width = max(btn[2] for btn in self.buttons["params"].values())
        top_btn_height = max(self.buttons["exit"][3], self.buttons["binary"][3])
        binary_area = {
            "x": max_btn_width + 5, "y": top_btn_height + 5,
            "w": SCREEN_WIDTH - max_btn_width - 10, "h": SCREEN_HEIGHT - top_btn_height - 10
        }
        while not self.exit_flag:
            img = self.cam.read()
            img.to_hsv() # 关键：将图像转换为HSV空间
            original_img = img.copy()
            img.draw_image(0, 0, self.ui_img)
            
            # 从 hsv_params 构建阈值
            current_threshold = (
                self.hsv_params["H_min"], self.hsv_params["H_max"],
                self.hsv_params["S_min"], self.hsv_params["S_max"],
                self.hsv_params["V_min"], self.hsv_params["V_max"]
            )

            if self.in_binary_mode:
                crop = original_img.crop(binary_area["x"], binary_area["y"], binary_area["w"], binary_area["h"])
                crop.binary([current_threshold])
                img.draw_image(binary_area["x"], binary_area["y"], crop)
                img.draw_rect(binary_area["x"], binary_area["y"], binary_area["w"], binary_area["h"], image.COLOR_RED, 1)

            touch_x, touch_y, pressed = self.ts.read()
            if pressed:
                adjusted_x, adjusted_y = image.resize_map_pos_reverse(
                    SCREEN_WIDTH, SCREEN_HEIGHT, self.disp.width(), self.disp.height(),
                    image.Fit.FIT_CONTAIN, touch_x, touch_y
                )
                self._handle_touch(adjusted_x, adjusted_y)
            
            self._update_ui_status(img)
            self.disp.show(img)
        return current_threshold

    def run_hybrid_tracking(self, threshold):
        """
        运行基于HSV的“区域锁定精确查找”追踪模式。
        """
        print("\nStarting ROI Validated HSV Tracking Mode...")
        while app.running():
            img = self.cam.read()
            img.to_hsv() # 关键：将图像转换为HSV空间
            
            # 1. 寻找最大的黑色色块作为我们的“感兴趣区域”(ROI)
            blobs = img.find_blobs([threshold], merge=True)
            
            if blobs:
                largest_blob = max(blobs, key=lambda b: b.area())
                
                if largest_blob.area() > MIN_AREA:
                    # 2. 在ROI内进行精确查找
                    roi = largest_blob.rect()
                    binary_img = img.copy().binary([threshold])
                    binary_img.dilate(1) # 膨胀操作，抵抗远距离影响
                    rects_in_roi = binary_img.find_rects(roi=roi)
                    
                    if rects_in_roi:
                        target_rect = max(rects_in_roi, key=lambda r: r.w() * r.h())
                        
                        # 3. 高优先级验证：尺寸和长宽比
                        w = target_rect.w()
                        h = target_rect.h()
                        
                        is_height_ok = 30 < h < 230
                        is_width_ok = 45 < w < 345
                        aspect_ratio = max(w, h) / min(w, h) if h != 0 and w != 0 else 0
                        is_aspect_ratio_ok = 1.0 < aspect_ratio < 2.0
                        
                        # 只有当所有高优先级条件都满足时，才进行最终验证
                        if is_height_ok and is_width_ok and is_aspect_ratio_ok:
                            corners = target_rect.corners()
                            center_x = sum(p[0] for p in corners) // 4
                            center_y = sum(p[1] for p in corners) // 4
                            
                            # 可视化 (在原始BGR图像上绘制)
                            bgr_img = self.cam.read() # 重新捕获一帧用于显示
                            for i in range(4):
                                p1, p2 = corners[i], corners[(i + 1) % 4]
                                bgr_img.draw_line(p1[0], p1[1], p2[0], p2[1], image.COLOR_GREEN, 2)
                            bgr_img.draw_cross(center_x, center_y, image.COLOR_RED, 3, 1)
                            
                            # 发送数据
                            data_packet_str = "D{}:{}E".format(center_x, center_y)
                            serial0.write(data_packet_str.encode())
                            print(f"Validated Center (Sent): ({center_x}, {center_y})")
                            
                            self.disp.show(bgr_img)
                            continue # 处理完后直接进入下一次循环

            self.disp.show(self.cam.read()) # 如果没找到目标，显示实时画面

if __name__ == "__main__":
    tracker = VisionTrackerConfig()
    print("Please adjust HSV thresholds for the BLACK tape border.")
    final_threshold = tracker.run_threshold_adjust()
    
    print("\nAdjustment complete! Final HSV threshold for BLACK:", final_threshold)
    tracker.run_hybrid_tracking(final_threshold)
