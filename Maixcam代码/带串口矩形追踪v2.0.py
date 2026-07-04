# 导入必要的模块
from maix import image, camera, display, app, time, uart
import math

# ------------------ 配置与常量定义 ------------------

# 屏幕与摄像头参数
SCREEN_WIDTH, SCREEN_HEIGHT = 320, 240
CAMERA_RESOLUTION = (SCREEN_WIDTH, SCREEN_HEIGHT)

# 串口通信常量
UART_DEVICE = "/dev/ttyS0" # 根据实际连接的串口修改
UART_BAUDRATE = 115200
usr_uart = uart.UART(UART_DEVICE, UART_BAUDRATE)

# LAB 颜色阈值
# thr_write: A4纸白色区域
thr_write = (55, 100, -20, 20, -20, 20)
# thr_black: 黑色胶带边框
thr_black = (0, 42, -20, 20, -20, 20)

# 目标中心偏移量 (可根据摄像头倾斜角度微调)
target_offset = [-1, -1]

# ------------------ 数据发送函数 ------------------

"""
def sending_data(x, y, pw, ph):
    
    #计算偏差并打包发送串口数据。
    #数据协议: 0xAA, 0, outx, outy, pw, ph, 0, 0, 0, 0xBB
    
    center_x, center_y = SCREEN_WIDTH // 2, SCREEN_HEIGHT // 2
    
    # 计算 x, y 相对屏幕中心的偏差 (-100 ~ 100)
    outx = x - center_x
    outy = y - center_y # MaixPy坐标系 Y轴向下为正，计算偏差时可能需要反转，取决于STM32如何处理
    
    # 限制范围
    outx = max(-100, min(100, outx))
    outy = max(-100, min(100, outy))

    # 确保数据在 signed char (-128 to 127) 范围内
    # 如果 outx 是 -100, (outx & 0xFF) 会得到 156, 这是正确的补码表示
    
    # 拼接字节
    # 注意：Python中的负数进行位运算可能需要处理补码
    # (val + 256) % 256 或 val & 0xFF 都可以得到正确的无符号8位表示
    data_packet = bytearray([
        0xaa,
        0,
        outx & 0xFF,
        outy & 0xFF,
        pw,
        ph,
        0, 0, 0,
        0xbb
    ])
    
    print(f"Sending: X_dev={outx}, Y_dev={outy}, PW={pw}, PH={ph}")
    usr_uart.write(data_packet)
"""

# ------------------ 主程序 ------------------

# 初始化相机和显示
cam = camera.Camera(*CAMERA_RESOLUTION)
disp = display.Display()

print("Starting ...")

while not app.need_exit():
    img = cam.read()
    
    # 1. 寻找所有可能的黑色边框
    black_blobs = img.find_blobs([thr_black], merge=False)

    if black_blobs:
        # 按面积从大到小排序，优先处理最大的候选框
        black_blobs.sort(key=lambda b: b.area(), reverse=True)
        
        for single_black_blob in black_blobs:
            # 2. 验证黑框是否为“空心”
            # 像素密度 = 真实像素数 / 包围框面积
            density = single_black_blob.pixels() / (single_black_blob.w() * single_black_blob.h())
            
            if density < 0.4: # 密度小于0.4，很可能是个框
                
                # 3. 在黑框内部寻找白色区域
                write_blobs = img.find_blobs([thr_write], area_threshold=100, roi=single_black_blob.rect(), merge=False)
                
                if write_blobs:
                    largest_white = max(write_blobs, key=lambda b: b.area())
                    
                    # 4. 最终验证：面积比例和中心点重合度
                    area_ratio = largest_white.pixels() / single_black_blob.pixels() if single_black_blob.pixels() > 0 else 0
                    is_area_ratio_ok = 1.5 < area_ratio < 8.0 # 适当放宽范围
                    
                    center_dist_x = abs(largest_white.cx() - single_black_blob.cx())
                    center_dist_y = abs(largest_white.cy() - single_black_blob.cy())
                    is_center_close = center_dist_x < 15 and center_dist_y < 15 # 适当放宽范围

                    if is_area_ratio_ok and is_center_close:
                        # --- 所有验证通过，找到最终目标 ---
                        
                        # 计算最终目标坐标
                        target_x = largest_white.cx() + target_offset[0]
                        target_y = largest_white.cy() + target_offset[1]
                        
                        # 可视化
                        img.draw_rectangle(single_black_blob.rect(), color=(255, 0, 255)) # 紫色框
                        img.draw_rectangle(largest_white.rect(), color=(0, 255, 0))     # 绿色框
                        img.draw_cross(target_x, target_y, color=(255, 0, 0), thickness=3) # 红色中心点
                        
                        # 发送数据
                        #sending_data(target_x, target_y, largest_white.w() // 2, largest_white.h() // 2)
                        
                        
                        # 找到最匹配的目标后，跳出循环，不再检查其他黑框
                        break 
                        
    disp.show(img)
