#include <SPI.h>
#include <MFRC522.h>

static const byte RC522_SS_PIN = 10U;
static const byte RC522_RST_PIN = 9U;
static const unsigned long SERIAL_BAUD_RATE = 9600UL;

static MFRC522 rfid(RC522_SS_PIN, RC522_RST_PIN);
static const char HEX_DIGITS[] = "0123456789ABCDEF";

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

void setup(void)
{
    Serial.begin(SERIAL_BAUD_RATE);
    SPI.begin();
    rfid.PCD_Init();
    delay(50U);
}

void loop(void)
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
    delay(300U);
}
