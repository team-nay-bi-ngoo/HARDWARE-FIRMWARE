import serial
import time

SERIAL_PORT = "/dev/ttyUSB0"
BAUD_RATE = 9600

try:
    ser = serial.Serial(
        SERIAL_PORT,
        BAUD_RATE,
        timeout=2
    )

    print("Connected to Arduino!")

    time.sleep(2)
    ser.reset_input_buffer()

    # Gui lenh PING
    ser.write(b"PING\n")
    ser.flush()

    response = ser.readline().decode("utf-8").strip()
    print("Arduino response:", response)

    # Gui lenh OPEN
    ser.write(b"OPEN\n")
    ser.flush()

    response = ser.readline().decode("utf-8").strip()
    print("Arduino response:", response)

    ser.close()

except Exception as e:
    print("ERROR:", e)