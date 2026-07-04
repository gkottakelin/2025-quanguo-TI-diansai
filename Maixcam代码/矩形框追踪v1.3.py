# 导入必要的模块
from maix import image, camera, display, time, touchscreen, app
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

# 其他常量
MIN_AREA = 10000 # 目标矩形/色块的最小有效面积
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
        # 优化旧方法：默认阈值改回识别黑色 (L通道亮度低)
        self.lab_params = {
            "L_min": 1, "L_max": 20,
            "A_min": -10, "A_max": 10,
            "B_min": -10, "B_max": 10
        }
        self.in_binary_mode = False
        self.exit_flag = False
        self.selected_param = None
        self.ui_img = image.Image(SCREEN_WIDTH, SCREEN_HEIGHT)
        self.buttons = {"exit": None, "binary": None, "params": {}}
        self._init_ui()

    def _init_ui(self):
        self.ui_img.draw_rect(0, 0, self.ui_img.width(), self.ui_img.height(), image.COLOR_WHITE)
        exit_label = "< Exit"
        self.buttons["exit"] = self._draw_button(exit_label, x=SCREEN_WIDTH - self._get_button_width(exit_label), y=0)
        binary_label = "< Binary"
        btn_width = self._get_button_width(binary_label)
        self.buttons["binary"] = self._draw_button(binary_label, x=(SCREEN_WIDTH - btn_width) // 2, y=0)
        param_labels = ["<L_min", "<L_max", "<A_min", "<A_max", "<B_min", "<B_max"]
        y_offset = 0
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

    def run_roi_validated_tracking(self, threshold):
        """
        运行“区域锁定精确查找”追踪模式。
        """
        print("\nStarting ROI Validated Tracking Mode...")
        print(" - Step 1: Find largest black blob.")
        print(" - Step 2: Find most likely rectangle inside that blob's ROI.")
        while app.running():
            img = self.cam.read()
            
            # --- 步骤 1: 寻找最大的黑色色块作为我们的“感兴趣区域”(ROI) ---
            blobs = img.find_blobs([threshold], merge=True)
            
            largest_blob = None
            if blobs:
                # 使用 max() 找到面积最大的色块
                largest_blob = max(blobs, key=lambda b: b.area())

            # 如果找到了足够大的色块，才进行下一步
            if largest_blob and largest_blob.area() > MIN_AREA:
                # 获取色块的包围框，这将是下一步搜索的范围
                roi = largest_blob.rect()

                # --- 步骤 2: 在锁定的ROI内，进行精确的矩形查找 ---
                binary_img = img.copy().binary([threshold])
                # 关键：传入 roi 参数来限定搜索范围
                rects_in_roi = binary_img.find_rects(roi=roi)
                
                if rects_in_roi:
                    # 在ROI内可能也找到多个，我们同样取最大的那个
                    target_rect = max(rects_in_roi, key=lambda r: r.w() * r.h())
                    
                    # 这是一个高可信度的结果，进行可视化
                    corners = target_rect.corners()
                    center_x = sum(p[0] for p in corners) // 4
                    center_y = sum(p[1] for p in corners) // 4
                    
                    # 绘制精确的绿色轮廓
                    for i in range(4):
                        p1, p2 = corners[i], corners[(i + 1) % 4]
                        img.draw_line(p1[0], p1[1], p2[0], p2[1], image.COLOR_GREEN, 2)
                    
                    # 绘制红色的中心十字
                    img.draw_cross(center_x, center_y, image.COLOR_RED, 10, 2)
                    print(f"Center: ({center_x}, {center_y})")

            # 将处理后的图像显示在屏幕上
            self.disp.show(img)

if __name__ == "__main__":
    tracker = VisionTrackerConfig()
    # 提示用户现在需要调节黑色阈值
    print("Please adjust thresholds for the BLACK tape border.")
    final_threshold = tracker.run_threshold_adjust()
    
    print("\nAdjustment complete! Final threshold for BLACK:", final_threshold)
    
    # 进入新的、更稳定的追踪模式
    tracker.run_roi_validated_tracking(final_threshold)
