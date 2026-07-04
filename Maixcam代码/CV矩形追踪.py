from maix import camera, display, image, app
import cv2
import numpy as np
import time

def find_black_rectangle_continuous():
    cam = camera.Camera(320, 320, fps=30)
    disp = display.Display()
    
    frame_count = 0
    start_time = time.time()
    fps = 0.0  # 初始化 FPS
    
    # 持续循环识别

    while not app.need_exit():
        img = cam.read()
        
        # 转换为OpenCV格式进行处理
        img_cv = image.image2cv(img, False, False)
        gray = cv2.cvtColor(img_cv, cv2.COLOR_RGB2GRAY)
        
        # 图像预处理
        blurred = cv2.GaussianBlur(gray, (5, 5), 0)
        edged = cv2.Canny(blurred, 50, 150)
        
        # 形态学操作
        kernel = np.ones((5, 5), np.uint8)
        dilated = cv2.dilate(edged, kernel, iterations=1)
        eroded = cv2.erode(dilated, kernel, iterations=1)
        

        # 查找轮廓
        contours, _ = cv2.findContours(eroded, cv2.RETR_EXTERNAL, cv2.CHAIN_APPROX_SIMPLE)
        
        if len(contours) > 0:
            # 筛选出所有四边形
            quadrilaterals = []
            for contour in contours:
                epsilon = 0.02 * cv2.arcLength(contour, True)
                approx = cv2.approxPolyDP(contour, epsilon, True)
                if len(approx) == 4:
                    quadrilaterals.append(contour)
            
            if quadrilaterals:
                # 选择面积最大的四边形
                largest_contour = max(quadrilaterals, key=cv2.contourArea)

                epsilon = 0.02 * cv2.arcLength(largest_contour, True)
                approx = cv2.approxPolyDP(largest_contour, epsilon, True)
                
                if len(approx) == 4:
                    corners = approx.reshape((4, 2))
                    
                    # 按顺序排列角点
                    rect = np.zeros((4, 2), dtype="int")
                    s = corners.sum(axis=1)
                    rect[0] = corners[np.argmin(s)]
                    rect[2] = corners[np.argmax(s)]
                    diff = np.diff(corners, axis=1)
                    rect[1] = corners[np.argmin(diff)]
                    rect[3] = corners[np.argmax(diff)]
                    

                    # 绘制角点和边框
                    for corner in rect:
                        cv2.circle(img_cv, tuple(corner), 4, (0, 255, 0), -1)
                    
                    for i in range(4):
                        cv2.line(img_cv, tuple(rect[i]), tuple(rect[(i + 1) % 4]), (0, 255, 0), 2)
                    
                    # 实时打印角点坐标
                    print(f"检测到矩形，四个角点: {rect}")
        
        # 计算并显示帧率
        frame_count += 1
        current_time = time.time()
        elapsed_time = current_time - start_time
        if elapsed_time >= 1.0:
            fps = frame_count / elapsed_time
            frame_count = 0

            start_time = current_time
        
        # 在图像上添加帧率文本
        cv2.putText(img_cv, f"FPS: {fps:.1f}", (10, 30), cv2.FONT_HERSHEY_SIMPLEX, 1, (0, 255, 0), 2)
        
        # 持续显示图像
        disp.show(img)
    
    # 清理资源
    del cam

if __name__ == "__main__":
    find_black_rectangle_continuous()