from maix import app, uart, pinmap, time
device = "/dev/ttyS0"
serial0 = uart.UART(device, 115200)
while not app.need_exit():
    serial0.write("Hello PC 1\r\n".encode())