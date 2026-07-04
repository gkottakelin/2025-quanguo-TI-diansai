# 导入必要的模块
from maix import image, camera, display, time, touchscreen, app, uart
import math

# ------------------ 配置与常量定义（集中管理可配置项） ------------------

# 屏幕与摄像头参数
SCREEN_WIDTH, SCREEN_HEIGHT = 320, 240
CAMERA_RESOLUTION = (SCREEN_WIDTH, SCREEN_HEIGHT)

# LAB 参数范围常量
PARAM_RANGES = {
    "L_min": (0, 100), "L_max": (0, 100),
    "A_min": (-128, 127), "A_max": (-128, 127),
    "B_min": (-128, 127), "B_max": (-128, 127)
}

# 串口通信常量
device = "/dev/ttyS0"
serial0 = uart.UART(device, 115200)

# 其他常量
MIN_AREA = 2000 # 目标矩形/色块的最小有效面积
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
        # 默认阈值设为识别黑色
        self.lab_params = {
            "L_min": 1, "L_max": 16,
            "A_min": -10, "A_max": 10,
            "B_min": -10, "B_max": 10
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
        self.ui_img.draw_string(x + BUTTON_MARGIN_X, y + BUTTON_MARGIN_Y, text, image.COLOR_WHITE)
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
            new_val = self.lab_params[param] + ADJUST_STEP
        else:
            new_val = self.lab_params[param] - ADJUST_STEP
        self.lab_params[param] = max(min_val, min(new_val, max_val))

    def run_threshold_adjust(self):
        max_btn_width = max(btn[2] for btn in self.buttons["params"].values())
        top_btn_height = max(self.buttons["exit"][3], self.buttons["binary"][3])
        binary_area = {
            "x": max_btn_width + 5, "y": top_btn_height + 5,
            "w": SCREEN_WIDTH - max_btn_width - 10, "h": SCREEN_HEIGHT - top_btn_height - 10
        }
        while not self.exit_flag:
            img = self.cam.read()
            original_img = img.copy()
            img.draw_image(0, 0, self.ui_img)
            current_threshold = tuple(self.lab_params.values())
            if self.in_binary_mode:
                crop = original_img.crop(binary_area["x"], binary_area["y"], binary_area["w"], binary_area["h"])
                # 在二值化视图中也加入膨胀，方便观察效果
                crop.binary([current_threshold]).dilate(1)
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
        运行混合验证追踪模式。
        该函数会同时使用 find_rects 和 find_blobs，并交叉验证结果以提高稳定性。
        """
        print("\nStarting hybrid tracking mode...")
        print(" - find_rects for precision, find_blobs for validation.")
        while app.running():
            img = self.cam.read()
            
            # 1. 二值化并进行膨胀操作，让细线变粗
            binary_img = img.copy().binary([threshold])
            binary_img.dilate(1) # 关键：对二值化后的白色区域进行1次膨胀
            
            # 2. 主要方法：在膨胀后的图像上寻找矩形
            rects = binary_img.find_rects()
            
            # 3. 辅助方法：寻找最大的黑色色块
            blobs = img.find_blobs([threshold], merge=True)
            
            largest_rect = None
            if rects:
                largest_rect = max(rects, key=lambda r: r.w() * r.h())

            largest_blob = None
            if blobs:
                largest_blob = max(blobs, key=lambda b: b.area())

            # 4. 交叉验证
            if largest_rect and largest_blob and largest_rect.w() * largest_rect.h() > MIN_AREA and largest_blob.area() > MIN_AREA:
                
                # --- 新增：长宽比验证 ---
                w = largest_rect.w()
                h = largest_rect.h()
                # 确保 h 不为0，计算长宽比（长边/短边）
                aspect_ratio = max(w, h) / min(w, h) if h != 0 and w != 0 else 0
                
                # 只有当长宽比在合理范围内时，才继续进行下一步验证
                if 1.0 < aspect_ratio < 2.0:
                    corners = largest_rect.corners()
                    center_x = sum(p[0] for p in corners) // 4
                    center_y = sum(p[1] for p in corners) // 4
                    
                    blob_bbox = largest_blob.rect()
                    
                    if (blob_bbox[0] < center_x < blob_bbox[0] + blob_bbox[2] and
                        blob_bbox[1] < center_y < blob_bbox[1] + blob_bbox[3]):
                        
                        for i in range(4):
                            p1 = corners[i]
                            p2 = corners[(i + 1) % 4]
                            img.draw_line(p1[0], p1[1], p2[0], p2[1], image.COLOR_GREEN, 2)
                        
                        img.draw_cross(center_x, center_y, image.COLOR_RED, 3, 1)
                        
                        data_packet_str = "D{}:{}E".format(center_x, center_y)
                        serial0.write(data_packet_str.encode())

                        print(f"Validated Center: ({center_x}, {center_y})")

            self.disp.show(img)

if __name__ == "__main__":
    tracker = VisionTrackerConfig()
    print("Please adjust thresholds for the BLACK tape border.")
    final_threshold = tracker.run_threshold_adjust()
    
    print("\nAdjustment complete! Final threshold for BLACK:", final_threshold)
    tracker.run_hybrid_tracking(final_threshold)
