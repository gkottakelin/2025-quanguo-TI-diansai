# 导入必要的模块
from maix import image, camera, display, app, time, uart, touchscreen
import math
import json # 导入 json 模块用于文件操作

# ------------------ 配置与常量定义 ------------------

# 屏幕与摄像头参数
SCREEN_WIDTH, SCREEN_HEIGHT = 320, 240
CAMERA_RESOLUTION = (SCREEN_WIDTH, SCREEN_HEIGHT)

# 串口通信常量
#UART_DEVICE = "/dev/ttyS0" # 根据实际连接的串口修改
UART_BAUDRATE = 115200
device = "/dev/ttyS0"
serial0 = uart.UART(device, 115200)

# ------------------ 配置文件路径 ------------------
CONFIG_FILE = "/root/tracker_config.json"

# LAB 参数范围常量
PARAM_RANGES = {
    "L_min": (0, 100), "L_max": (0, 100),
    "A_min": (-128, 127), "A_max": (-128, 127),
    "B_min": (-128, 127), "B_max": (-128, 127)
}

# 其他常量
ADJUST_STEP = 2
BUTTON_MARGIN_X = 4
BUTTON_MARGIN_Y = 4

# ------------------ 核心类定义 ------------------

class VisionTracker:
    def __init__(self):
        # 硬件初始化
        self.cam = camera.Camera(*CAMERA_RESOLUTION)
        self.disp = display.Display()
        self.ts = touchscreen.TouchScreen()
        #self.uart = uart.UART(UART_DEVICE, UART_BAUDRATE)

        # 阈值参数 (默认值)
        self.thresholds = {
            "black": {"L_min": 0, "L_max": 42, "A_min": -20, "A_max": 20, "B_min": -20, "B_max": 20},
            "white": {"L_min": 55, "L_max": 100, "A_min": -20, "A_max": 20, "B_min": -20, "B_max": 20}
        }
        
        # --- 启动时加载LAB阈值配置 ---
        self._load_config()
        
        # UI 状态变量
        self.editing_target = "black" # 当前调节的目标: "black" 或 "white"
        self.in_binary_mode = False
        self.exit_flag = False
        self.selected_param = None
        self.ui_img = image.Image(SCREEN_WIDTH, SCREEN_HEIGHT)
        self.buttons = {"exit": None, "binary": None, "target": None, "params": {}}
        self._init_ui()

    # --- 加载和保存配置 ---
    def _load_config(self):
        try:
            with open(CONFIG_FILE, "r") as f:
                config_data = json.load(f)
                # 验证加载的数据是否完整
                if "black" in config_data and "white" in config_data:
                    self.thresholds = config_data
                    print(f"Successfully loaded thresholds from {CONFIG_FILE}")
                else:
                    print("Config file is incomplete. Using default thresholds.")
        except (OSError, ValueError):
            print(f"Config file not found or invalid. Using default thresholds.")
            pass # 文件不存在或格式错误，则使用默认值

    def _save_config(self):
        try:
            with open(CONFIG_FILE, "w") as f:
                json.dump(self.thresholds, f)
                print(f"Successfully saved thresholds to {CONFIG_FILE}")
        except OSError as e:
            print(f"Error: Could not save config file. {e}")

    # --- UI 辅助函数 ---
    def _init_ui(self):
        self.ui_img.draw_rect(0, 0, self.ui_img.width(), self.ui_img.height(), image.COLOR_WHITE)
        self.buttons["exit"] = self._draw_button("< Exit", x=SCREEN_WIDTH - self._get_button_width("< Exit"), y=0)
        self.buttons["binary"] = self._draw_button("< Binary", x=(SCREEN_WIDTH - self._get_button_width("< Binary")) // 2, y=0)
        self.buttons["target"] = self._draw_button("< Target", x=SCREEN_WIDTH - self._get_button_width("< Target") - self._get_button_width("< Exit"), y=0)
        
        param_labels = ["<L_min", "<L_max", "<A_min", "<A_max", "<B_min", "<B_max"]
        y_offset = 0
        for label in param_labels:
            self.buttons["params"][label] = self._draw_button(label, x=0, y=y_offset)
            y_offset += self.buttons["params"][label][3]

    def _get_text_size(self, text): return image.string_size(text)
    def _get_button_width(self, text): return 2 * BUTTON_MARGIN_X + self._get_text_size(text)[0]
    def _get_button_height(self, text): return 2 * BUTTON_MARGIN_Y + self._get_text_size(text)[1]
    def _draw_button(self, text, x, y):
        w, h = self._get_button_width(text), self._get_button_height(text)
        self.ui_img.draw_rect(x, y, w, h, image.COLOR_WHITE, 2)
        self.ui_img.draw_string(x + BUTTON_MARGIN_X, y + BUTTON_MARGIN_Y, text, image.COLOR_WHITE)
        return [x, y, w, h]
    def _is_touch_in_button(self, x, y, btn_pos): return (btn_pos[0] < x < btn_pos[0] + btn_pos[2]) and (btn_pos[1] < y < btn_pos[1] + btn_pos[3])

    def _update_ui_status(self, img):
        status_y = sum(btn[3] for btn in self.buttons["params"].values()) + 10
        img.draw_rect(0, status_y, SCREEN_WIDTH, SCREEN_HEIGHT - status_y, image.COLOR_WHITE)
        
        target_text = f"Editing: {self.editing_target.upper()}"
        img.draw_string(SCREEN_WIDTH - 150, status_y + 20, target_text, image.COLOR_BLUE)

        current_params = self.thresholds[self.editing_target]
        for i, (param, value) in enumerate(current_params.items()):
            color = image.COLOR_RED if param == self.selected_param else image.COLOR_BLACK
            img.draw_string(10, status_y + i * 15, f"{param}: {value}", color)
        mode_text = "Binary: ON" if self.in_binary_mode else "Binary: OFF"
        img.draw_string(SCREEN_WIDTH - 150, status_y, mode_text, image.COLOR_BLACK)

    def _handle_touch(self, x, y):
        if self._is_touch_in_button(x, y, self.buttons["exit"]): self.exit_flag = True
        elif self._is_touch_in_button(x, y, self.buttons["binary"]): self.in_binary_mode = not self.in_binary_mode
        elif self._is_touch_in_button(x, y, self.buttons["target"]):
            self.editing_target = "white" if self.editing_target == "black" else "black"
        else:
            for label, btn_pos in self.buttons["params"].items():
                if self._is_touch_in_button(x, y, btn_pos):
                    self.selected_param = label[1:]
                    return
            if x > SCREEN_WIDTH / 2 and self.selected_param: self._adjust_param(y)

    def _adjust_param(self, touch_y):
        param = self.selected_param
        min_val, max_val = PARAM_RANGES[param]
        current_params = self.thresholds[self.editing_target]
        if touch_y < SCREEN_HEIGHT / 2: new_val = current_params[param] + ADJUST_STEP
        else: new_val = current_params[param] - ADJUST_STEP
        current_params[param] = max(min_val, min(new_val, max_val))

    # --- 阈值调节主函数 ---
    def run_threshold_adjust(self):
        print("Starting Threshold Adjustment UI...")
        self.exit_flag = False # 重置退出标志
        while not self.exit_flag:
            img = self.cam.read()
            original_img = img.copy()
            img.draw_image(0, 0, self.ui_img)
            
            current_params = self.thresholds[self.editing_target]
            current_threshold_tuple = tuple(current_params.values())

            if self.in_binary_mode:
                max_btn_width = max(btn[2] for btn in self.buttons["params"].values())
                top_btn_height = self.buttons["exit"][3]
                binary_area = {
                    "x": max_btn_width + 5, "y": top_btn_height + 5,
                    "w": SCREEN_WIDTH - max_btn_width - 10, "h": SCREEN_HEIGHT - top_btn_height - 130
                }
                crop = original_img.crop(binary_area["x"], binary_area["y"], binary_area["w"], binary_area["h"])
                crop.binary([current_threshold_tuple])
                img.draw_image(binary_area["x"], binary_area["y"], crop)
                img.draw_rect(binary_area["x"], binary_area["y"], binary_area["w"], binary_area["h"], image.COLOR_RED, 1)

            touch_x, touch_y, pressed = self.ts.read()
            if pressed:
                adj_x, adj_y = image.resize_map_pos_reverse(SCREEN_WIDTH, SCREEN_HEIGHT, self.disp.width(), self.disp.height(), image.Fit.FIT_CONTAIN, touch_x, touch_y)
                self._handle_touch(adj_x, adj_y)
            
            self._update_ui_status(img)
            self.disp.show(img)
        
        # --- 退出时保存配置 ---
        self._save_config()
        
        final_thr_black = tuple(self.thresholds["black"].values())
        final_thr_write = tuple(self.thresholds["white"].values())
        return final_thr_black, final_thr_write

    # --- 数据发送函数 ---
    def sending_data(self, x, y, pw, ph):
        #center_x, center_y = SCREEN_WIDTH // 2, SCREEN_HEIGHT // 2
        a="D{},{},{},{}".format(x,y,pw,ph)
        serial0.write(a.encode())
        #outx = max(-100, min(100, x - center_x))
        #outy = max(-100, min(100, y - center_y))
        
        #data_packet = bytearray([0xaa, 0, outx & 0xFF, outy & 0xFF, pw, ph, 0, 0, 0, 0xbb])
        #print(f"Sending: X_dev={outx}, Y_dev={outy}, PW={pw}, PH={ph}")
        #self.uart.write(bytes(data_packet))

    # --- 追踪主函数 ---
    def run_ported_tracking(self, thr_black, thr_write):
        print("\nStarting Ported Tracking Mode...")
        target_offset = [0, 0] # 目标中心偏移量

        while not app.need_exit():
            img = self.cam.read()
            
            black_blobs = img.find_blobs([thr_black], merge=False)

            if black_blobs:
                black_blobs.sort(key=lambda b: b.area(), reverse=True)
                
                for single_black_blob in black_blobs:
                    if single_black_blob.w() == 0 or single_black_blob.h() == 0: continue
                    density = single_black_blob.pixels() / (single_black_blob.w() * single_black_blob.h())
                    
                    if density < 0.4:
                        write_blobs = img.find_blobs([thr_write], pixels_threshold=1000, roi=single_black_blob.rect(), merge=False)
                        
                        if write_blobs:
                            largest_white = max(write_blobs, key=lambda b: b.area())
                            
                            area_ratio = largest_white.pixels() / single_black_blob.pixels() if single_black_blob.pixels() > 0 else 0
                            is_area_ratio_ok = 1.5 < area_ratio < 8.0
                            
                            center_dist_x = abs(largest_white.cx() - single_black_blob.cx())
                            center_dist_y = abs(largest_white.cy() - single_black_blob.cy())
                            is_center_close = center_dist_x < 15 and center_dist_y < 15

                            if is_area_ratio_ok and is_center_close:
                                target_x = largest_white.cx() + target_offset[0]
                                target_y = largest_white.cy() + target_offset[1]
                                
                                rect_black = single_black_blob.rect()
                                rect_white = largest_white.rect()
                                
                                img.draw_rect(rect_black[0], rect_black[1], rect_black[2], rect_black[3], image.COLOR_BLUE, 2)
                                img.draw_rect(rect_white[0], rect_white[1], rect_white[2], rect_white[3], image.COLOR_GREEN, 2)
                                img.draw_cross(target_x, target_y, image.COLOR_RED, thickness=1)
                                
                                self.sending_data(target_x, target_y, largest_white.w() // 2, largest_white.h() // 2)
                                
                                break # 找到目标，跳出循环
                                
            self.disp.show(img)

# ------------------ 程序入口 ------------------
if __name__ == "__main__":
    tracker = VisionTracker()
    
    # 运行阈值调节界面
    final_thr_black, final_thr_write = tracker.run_threshold_adjust()
    
    print("\nAdjustment complete!")
    print(f"Final Black Threshold: {final_thr_black}")
    print(f"Final White Threshold: {final_thr_write}")
    
    # 使用调节好的阈值进入追踪模式
    tracker.run_ported_tracking(final_thr_black, final_thr_write)
