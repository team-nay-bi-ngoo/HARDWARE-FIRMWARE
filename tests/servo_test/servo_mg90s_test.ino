
#include <Servo.h>

#define SERVO_PIN 6

Servo myServo;

void setup()
{
    // Khởi tạo giao tiếp Serial
    Serial.begin(9600);

    // Gắn servo vào chân D6
    myServo.attach(SERVO_PIN);

    // Đưa servo về vị trí ban đầu 0 độ
    myServo.write(0);

    Serial.println("=== SERVO CONTROL ===");
    Serial.println("Nhap 1: Quay den 90 do");
    Serial.println("Nhap 0: Quay ve 0 do");
}

void loop()
{
    // Kiểm tra xem người dùng có nhập dữ liệu không
    if (Serial.available() > 0)
    {
        char command = Serial.read();

        if (command == '1')
        {
            myServo.write(90);
            Serial.println("Servo dang quay den 90 do");
        }
        else if (command == '0')
        {
            myServo.write(0);
            Serial.println("Servo dang quay ve 0 do");
        }
        else if (command != '\n' && command != '\r')
        {
            Serial.println("Lenh khong hop le! Hay nhap 0 hoac 1.");
        }
    }
}
