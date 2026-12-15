#include <SPI.h>
#include <MFRC522.h>
#include <Servo.h>

static const byte RC522_SS_PIN = 10U;
static const byte RC522_RST_PIN = 9U;
static const byte SERVO_PIN = 6U;

static const byte SERVO_LOCKED_ANGLE = 0U;
static const byte SERVO_UNLOCKED_ANGLE = 90U;
static const unsigned long SERVO_OPEN_TIME_MS = 60000UL;
static const unsigned long SERIAL_BAUD_RATE = 9600UL;

static const byte AUTHORIZED_UID_LENGTH = 4U;
static const byte AUTHORIZED_UID_COUNT = 3U;
static const byte AUTHORIZED_UIDS[AUTHORIZED_UID_COUNT][AUTHORIZED_UID_LENGTH] =
{
    {0x7CU, 0xD1U, 0x86U, 0x4FU},
    {0x84U, 0x9CU, 0xD9U, 0x4FU},
    {0xC5U, 0xF5U, 0xD9U, 0x4FU}
};

static const char HEX_DIGITS[] = "0123456789ABCDEF";

static MFRC522 rfid(RC522_SS_PIN, RC522_RST_PIN);
static Servo lock_servo;
static bool servo_is_unlocked = false;
static unsigned long servo_unlocked_at = 0UL;

static void print_uid(void)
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

static bool is_authorized_uid(void)
{
    byte card_index;
    byte byte_index;

    if (rfid.uid.size != AUTHORIZED_UID_LENGTH)
    {
        return false;
    }

    for (card_index = 0U; card_index < AUTHORIZED_UID_COUNT; card_index++)
    {
        bool matches = true;

        for (byte_index = 0U; byte_index < AUTHORIZED_UID_LENGTH; byte_index++)
        {
            if (rfid.uid.uidByte[byte_index] != AUTHORIZED_UIDS[card_index][byte_index])
            {
                matches = false;
                break;
            }
        }

        if (matches == true)
        {
            return true;
        }
    }

    return false;
}

static void unlock_servo(void)
{
    lock_servo.write(SERVO_UNLOCKED_ANGLE);
    servo_is_unlocked = true;
    servo_unlocked_at = millis();
    Serial.println(F("AUTHORIZED: servo held at 90 degrees for up to 60 seconds."));
}

static void lock_servo_now(void)
{
    if (servo_is_unlocked == true)
    {
        lock_servo.write(SERVO_LOCKED_ANGLE);
        servo_is_unlocked = false;
        Serial.println(F("DENIED: servo returned to 0 degrees immediately."));
    }
}

static void return_servo_to_locked_position(void)
{
    if ((servo_is_unlocked == true) &&
        ((millis() - servo_unlocked_at) >= SERVO_OPEN_TIME_MS))
    {
        lock_servo.write(SERVO_LOCKED_ANGLE);
        servo_is_unlocked = false;
        Serial.println(F("One-minute timeout: servo returned to 0 degrees."));
    }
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

    print_uid();
    if (is_authorized_uid() == true)
    {
        unlock_servo();
    }
    else
    {
        Serial.println(F("DENIED: UID is not in the authorized list."));
        lock_servo_now();
    }

    rfid.PICC_HaltA();
    rfid.PCD_StopCrypto1();
}

void setup(void)
{
    Serial.begin(SERIAL_BAUD_RATE);
    SPI.begin();
    rfid.PCD_Init();

    lock_servo.attach(SERVO_PIN);
    lock_servo.write(SERVO_LOCKED_ANGLE);

    Serial.println(F("RFID whitelist servo test ready."));
}

void loop(void)
{
    return_servo_to_locked_position();
    scan_card();
}
