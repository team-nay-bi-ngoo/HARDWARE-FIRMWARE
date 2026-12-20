/**
 * @file RFID_3_Valid_Cards_Servo.ino
 * @brief Standalone 3-card RFID + Servo test sketch (MISRA C:2012 compliant).
 */

#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>
#include <Servo.h>
#include <stdbool.h>
#include <stdint.h>

#define RC522_SS_PIN           (10U)
#define RC522_RST_PIN          (9U)
#define SERVO_PIN              (6U)
#define SERVO_LOCKED_ANGLE     (0U)
#define SERVO_UNLOCKED_ANGLE   (90U)
#define SERVO_OPEN_TIME_MS     (60000UL)
#define SERIAL_BAUD_RATE       (9600UL)
#define AUTHORIZED_UID_LENGTH  (4U)
#define AUTHORIZED_UID_COUNT   (3U)

static const uint8_t AUTHORIZED_UIDS[AUTHORIZED_UID_COUNT][AUTHORIZED_UID_LENGTH] =
{
    {0x7CU, 0xD1U, 0x86U, 0x4FU},
    {0x84U, 0x9CU, 0xD9U, 0x4FU},
    {0xC5U, 0xF5U, 0xD9U, 0x4FU}
};

static const char HEX_DIGITS[17U] = "0123456789ABCDEF";

static MFRC522  g_rfid(RC522_SS_PIN, RC522_RST_PIN);
static Servo    g_lock_servo;
static bool     g_servo_is_unlocked = false;
static uint32_t g_servo_unlocked_at = 0UL;

static void print_uid(void)
{
    uint8_t index;
    uint8_t uid_size = (uint8_t)g_rfid.uid.size;
    uint8_t uid_byte;

    (void)Serial.print(F("UID:"));
    for (index = 0U; index < uid_size; index++)
    {
        uid_byte = (uint8_t)g_rfid.uid.uidByte[index];
        (void)Serial.print(HEX_DIGITS[(uint8_t)((uid_byte >> 4U) & 0x0FU)]);
        (void)Serial.print(HEX_DIGITS[(uint8_t)(uid_byte & 0x0FU)]);
    }
    (void)Serial.println();
}

static bool is_authorized_uid(void)
{
    bool authorized = false;
    uint8_t card_index;
    uint8_t byte_index;
    bool matches;

    if ((uint8_t)g_rfid.uid.size == AUTHORIZED_UID_LENGTH)
    {
        for (card_index = 0U; (card_index < AUTHORIZED_UID_COUNT) && (authorized == false); card_index++)
        {
            matches = true;
            for (byte_index = 0U; byte_index < AUTHORIZED_UID_LENGTH; byte_index++)
            {
                if ((uint8_t)g_rfid.uid.uidByte[byte_index] != AUTHORIZED_UIDS[card_index][byte_index])
                {
                    matches = false;
                }
            }

            if (matches == true)
            {
                authorized = true;
            }
        }
    }

    return authorized;
}

static void unlock_servo(uint32_t now_ms)
{
    g_lock_servo.write((int)SERVO_UNLOCKED_ANGLE);
    g_servo_is_unlocked = true;
    g_servo_unlocked_at = now_ms;
    (void)Serial.println(F("AUTHORIZED: servo held at 90 degrees for up to 60 seconds."));
}

static void lock_servo_now(void)
{
    if (g_servo_is_unlocked == true)
    {
        g_lock_servo.write((int)SERVO_LOCKED_ANGLE);
        g_servo_is_unlocked = false;
        (void)Serial.println(F("DENIED: servo returned to 0 degrees immediately."));
    }
}

static void return_servo_to_locked_position(uint32_t now_ms)
{
    if ((g_servo_is_unlocked == true) &&
        ((uint32_t)(now_ms - g_servo_unlocked_at) >= SERVO_OPEN_TIME_MS))
    {
        g_lock_servo.write((int)SERVO_LOCKED_ANGLE);
        g_servo_is_unlocked = false;
        (void)Serial.println(F("One-minute timeout: servo returned to 0 degrees."));
    }
}

static void scan_card(uint32_t now_ms)
{
    if (g_rfid.PICC_IsNewCardPresent() == true)
    {
        if (g_rfid.PICC_ReadCardSerial() == true)
        {
            print_uid();
            if (is_authorized_uid() == true)
            {
                unlock_servo(now_ms);
            }
            else
            {
                (void)Serial.println(F("DENIED: UID is not in the authorized list."));
                lock_servo_now();
            }

            g_rfid.PICC_HaltA();
            g_rfid.PCD_StopCrypto1();
        }
    }
}

void setup(void)
{
    Serial.begin(SERIAL_BAUD_RATE);
    SPI.begin();
    g_rfid.PCD_Init();

    (void)g_lock_servo.attach((int)SERVO_PIN);
    g_lock_servo.write((int)SERVO_LOCKED_ANGLE);
    g_servo_is_unlocked = false;

    (void)Serial.println(F("RFID whitelist servo test ready."));
}

void loop(void)
{
    uint32_t now_ms = (uint32_t)millis();
    return_servo_to_locked_position(now_ms);
    scan_card(now_ms);
}
