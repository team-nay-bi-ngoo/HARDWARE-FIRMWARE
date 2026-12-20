/**
 * @file servo_mg90s_test.ino
 * @brief Servo MG90S serial control test sketch (MISRA C:2012 compliant).
 */

#include <Arduino.h>
#include <Servo.h>
#include <stdint.h>

#define SERVO_PIN            (6U)
#define SERVO_LOCKED_DEG     (0U)
#define SERVO_UNLOCKED_DEG   (90U)
#define SERIAL_BAUD_RATE     (9600UL)

static Servo g_servo;

void setup(void)
{
    Serial.begin(SERIAL_BAUD_RATE);
    (void)g_servo.attach((int)SERVO_PIN);
    g_servo.write((int)SERVO_LOCKED_DEG);

    (void)Serial.println(F("=== SERVO CONTROL ==="));
    (void)Serial.println(F("Nhap 1: Quay den 90 do"));
    (void)Serial.println(F("Nhap 0: Quay ve 0 do"));
}

void loop(void)
{
    int16_t raw_byte;
    char command;

    if (Serial.available() > 0)
    {
        raw_byte = (int16_t)Serial.read();
        if (raw_byte >= 0)
        {
            command = (char)raw_byte;
            switch (command)
            {
                case '1':
                    g_servo.write((int)SERVO_UNLOCKED_DEG);
                    (void)Serial.println(F("Servo dang quay den 90 do"));
                    break;

                case '0':
                    g_servo.write((int)SERVO_LOCKED_DEG);
                    (void)Serial.println(F("Servo dang quay ve 0 do"));
                    break;

                case '\n':
                case '\r':
                    /* Ignore line endings */
                    break;

                default:
                    (void)Serial.println(F("Lenh khong hop le! Hay nhap 0 hoac 1."));
                    break;
            }
        }
    }
}
