#include <SPI.h>
#include <MFRC522.h>

#include "rc522_misra_test.h"

static const uint8_t RC522_SS_PIN = 10U;
static const uint8_t RC522_RST_PIN = 9U;
static const unsigned long SERIAL_BAUD_RATE = 9600UL;

static MFRC522 rfid(RC522_SS_PIN, RC522_RST_PIN);
static char uid_text[RC522_UID_TEXT_CAPACITY];

void setup(void)
{
    Serial.begin(SERIAL_BAUD_RATE);
    SPI.begin();
    rfid.PCD_Init();
    delay(50U);

    Serial.println(F("RC522 RFID test"));
    Serial.print(F("Version="));
    Serial.println(rfid.PCD_ReadRegister(MFRC522::VersionReg), HEX);
    Serial.println(F("Tap a 13.56 MHz ISO14443A card/tag."));
}

void loop(void)
{
    if (rfid.PICC_IsNewCardPresent() == false)
    {
        return;
    }

    if (rfid.PICC_ReadCardSerial() == false)
    {
        Serial.println(F("Card detected, UID read failed."));
        return;
    }

    if (rc522_format_uid(
            rfid.uid.uidByte,
            rfid.uid.size,
            uid_text,
            RC522_UID_TEXT_CAPACITY) != 0U)
    {
        Serial.print(F("UID: "));
        Serial.println(uid_text);
    }
    else
    {
        Serial.println(F("UID format error."));
    }

    rfid.PICC_HaltA();
    rfid.PCD_StopCrypto1();
    delay(500U);
}
