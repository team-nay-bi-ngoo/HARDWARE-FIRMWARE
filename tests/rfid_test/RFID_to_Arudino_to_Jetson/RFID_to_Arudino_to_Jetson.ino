/**
 * @file RFID_to_Arudino_to_Jetson.ino
 * @brief Legacy text-protocol RFID + Servo test sketch (MISRA C:2012 compliant).
 */

#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>
#include <Servo.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#define RC522_SS_PIN          (10U)
#define RC522_RST_PIN         (9U)
#define SERVO_PIN             (6U)
#define SERVO_LOCKED_ANGLE    (0U)
#define SERVO_UNLOCKED_ANGLE  (90U)
#define UNLOCK_DURATION_MS    (5000UL)
#define SERIAL_BAUD_RATE      (9600UL)
#define CMD_BUFFER_SIZE       (24U)

static const char HEX_DIGITS[17U] = "0123456789ABCDEF";

static MFRC522  g_rfid(RC522_SS_PIN, RC522_RST_PIN);
static Servo    g_lock_servo;
static bool     g_is_unlocked      = false;
static uint32_t g_unlocked_at      = 0UL;
static char     g_command_buffer[CMD_BUFFER_SIZE];
static uint8_t  g_command_length   = 0U;
static bool     g_command_overflow = false;

static void report_state(void)
{
    (void)Serial.print(F("STATE:"));
    if (g_is_unlocked == true)
    {
        (void)Serial.println(F("UNLOCKED"));
    }
    else
    {
        (void)Serial.println(F("LOCKED"));
    }
}

static void lock_now(void)
{
    g_lock_servo.write((int)SERVO_LOCKED_ANGLE);
    if (g_is_unlocked == true)
    {
        g_is_unlocked = false;
        (void)Serial.println(F("STATE:LOCKED"));
    }
}

static void unlock_for_five_seconds(uint32_t now_ms)
{
    g_lock_servo.write((int)SERVO_UNLOCKED_ANGLE);
    g_is_unlocked = true;
    g_unlocked_at = now_ms;
    (void)Serial.println(F("ACK:UNLOCK"));
    report_state();
}

static void handle_command(const char * const command, uint32_t now_ms)
{
    if (command != NULL)
    {
        if (strcmp(command, "UNLOCK") == 0)
        {
            unlock_for_five_seconds(now_ms);
        }
        else if (strcmp(command, "LOCK") == 0)
        {
            lock_now();
            (void)Serial.println(F("ACK:LOCK"));
            report_state();
        }
        else if (strcmp(command, "STATUS") == 0)
        {
            report_state();
        }
        else
        {
            (void)Serial.println(F("ERROR:UNKNOWN_COMMAND"));
        }
    }
}

static void receive_commands(uint32_t now_ms)
{
    int16_t raw_byte;
    char incoming;

    while (Serial.available() > 0)
    {
        raw_byte = (int16_t)Serial.read();
        if (raw_byte >= 0)
        {
            incoming = (char)raw_byte;
            if (incoming == '\r')
            {
                /* Ignore carriage return */
            }
            else if (incoming == '\n')
            {
                if (g_command_overflow == true)
                {
                    (void)Serial.println(F("ERROR:COMMAND_TOO_LONG"));
                }
                else if (g_command_length > 0U)
                {
                    g_command_buffer[g_command_length] = '\0';
                    handle_command(g_command_buffer, now_ms);
                }
                else
                {
                    /* Empty line ignored */
                }

                g_command_length = 0U;
                g_command_overflow = false;
            }
            else
            {
                if (g_command_overflow == false)
                {
                    if (g_command_length < (uint8_t)(CMD_BUFFER_SIZE - 1U))
                    {
                        g_command_buffer[g_command_length] = incoming;
                        g_command_length++;
                    }
                    else
                    {
                        g_command_overflow = true;
                    }
                }
            }
        }
    }
}

static void send_uid_to_jetson(void)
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

static void scan_card(void)
{
    if (g_rfid.PICC_IsNewCardPresent() == true)
    {
        if (g_rfid.PICC_ReadCardSerial() == true)
        {
            send_uid_to_jetson();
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
    lock_now();
    (void)Serial.println(F("READY"));
    report_state();
}

void loop(void)
{
    uint32_t now_ms = (uint32_t)millis();

    receive_commands(now_ms);

    if ((g_is_unlocked == true) &&
        ((uint32_t)(now_ms - g_unlocked_at) >= UNLOCK_DURATION_MS))
    {
        lock_now();
    }

    scan_card();
}
