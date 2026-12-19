#include <SPI.h>
#include <MFRC522.h>
#include <Servo.h>
#include <string.h>

static const byte RC522_SS_PIN = 10U;
static const byte RC522_RST_PIN = 9U;
static const byte SERVO_PIN = 6U;

static const byte SERVO_LOCKED_ANGLE = 0U;
static const byte SERVO_UNLOCKED_ANGLE = 90U;
static const unsigned long UNLOCK_DURATION_MS = 5000UL;
static const unsigned long SERIAL_BAUD_RATE = 9600UL;

static MFRC522 rfid(RC522_SS_PIN, RC522_RST_PIN);
static Servo lock_servo;
static bool is_unlocked = false;
static unsigned long unlocked_at = 0UL;
static char command_buffer[24];
static byte command_length = 0U;
static bool command_overflow = false;
static const char HEX_DIGITS[] = "0123456789ABCDEF";

static void report_state(void)
{
    Serial.print(F("STATE:"));
    Serial.println(is_unlocked ? F("UNLOCKED") : F("LOCKED"));
}

static void lock_now(void)
{
    lock_servo.write(SERVO_LOCKED_ANGLE);
    if (is_unlocked == true)
    {
        is_unlocked = false;
        Serial.println(F("STATE:LOCKED"));
    }
}

static void unlock_for_five_seconds(void)
{
    lock_servo.write(SERVO_UNLOCKED_ANGLE);
    is_unlocked = true;
    unlocked_at = millis();
    Serial.println(F("ACK:UNLOCK"));
    report_state();
}

static void handle_command(const char *command)
{
    if (strcmp(command, "UNLOCK") == 0)
    {
        unlock_for_five_seconds();
    }
    else if (strcmp(command, "LOCK") == 0)
    {
        lock_now();
        Serial.println(F("ACK:LOCK"));
        report_state();
    }
    else if (strcmp(command, "STATUS") == 0)
    {
        report_state();
    }
    else
    {
        Serial.println(F("ERROR:UNKNOWN_COMMAND"));
    }
}

static void receive_commands(void)
{
    while (Serial.available() > 0)
    {
        const char incoming = (char)Serial.read();

        if (incoming == '\r')
        {
            continue;
        }

        if (incoming == '\n')
        {
            if (command_overflow == true)
            {
                Serial.println(F("ERROR:COMMAND_TOO_LONG"));
            }
            else if (command_length > 0U)
            {
                command_buffer[command_length] = '\0';
                handle_command(command_buffer);
            }

            command_length = 0U;
            command_overflow = false;
            continue;
        }

        if (command_overflow == false)
        {
            if (command_length < (sizeof(command_buffer) - 1U))
            {
                command_buffer[command_length] = incoming;
                command_length++;
            }
            else
            {
                command_overflow = true;
            }
        }
    }
}

static void send_uid_to_jetson(void)
{
    byte index;

    Serial.print(F("UID:"));
    for (index = 0U; index < rfid.uid.size; index++)
    {
        const byte uid_byte = rfid.uid.uidByte[index];
        Serial.print(HEX_DIGITS[(uid_byte >> 4U) & 0x0FU]);
        Serial.print(HEX_DIGITS[uid_byte & 0x0FU]);
    }
    Serial.println();
}

static void scan_card(void)
{
    if (rfid.PICC_IsNewCardPresent() == false)
    {
        return;
    }

    if (rfid.PICC_ReadCardSerial() == false)
    {
        return;
    }

    send_uid_to_jetson();
    rfid.PICC_HaltA();
    rfid.PCD_StopCrypto1();
}

void setup(void)
{
    Serial.begin(SERIAL_BAUD_RATE);
    SPI.begin();
    rfid.PCD_Init();

    lock_servo.attach(SERVO_PIN);
    lock_now();
    Serial.println(F("READY"));
    report_state();
}

void loop(void)
{
    receive_commands();

    if ((is_unlocked == true) &&
        ((millis() - unlocked_at) >= UNLOCK_DURATION_MS))
    {
        lock_now();
    }

    scan_card();
}
