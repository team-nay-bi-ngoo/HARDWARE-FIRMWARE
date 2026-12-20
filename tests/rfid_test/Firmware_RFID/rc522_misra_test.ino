/**
 * @file rc522_misra_test.ino
 * @brief RC522 RFID reader test sketch (MISRA C:2012 compliant).
 */

#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>
#include <stdint.h>

#include "rc522_misra_test.h"

#define RC522_SS_PIN       (10U)
#define RC522_RST_PIN      (9U)
#define SERIAL_BAUD_RATE   (9600UL)
#define INIT_DELAY_MS      (50UL)
#define SCAN_DELAY_MS      (500UL)

static MFRC522 g_rfid(RC522_SS_PIN, RC522_RST_PIN);
static char    g_uid_text[RC522_UID_TEXT_CAPACITY];

void setup(void)
{
    uint8_t version_reg;

    Serial.begin(SERIAL_BAUD_RATE);
    SPI.begin();
    g_rfid.PCD_Init();
    delay(INIT_DELAY_MS);

    version_reg = (uint8_t)g_rfid.PCD_ReadRegister(MFRC522::VersionReg);
    (void)Serial.println(F("RC522 RFID test"));
    (void)Serial.print(F("Version="));
    (void)Serial.println(version_reg, HEX);
    (void)Serial.println(F("Tap a 13.56 MHz ISO14443A card/tag."));
}

void loop(void)
{
    if (g_rfid.PICC_IsNewCardPresent() == true)
    {
        if (g_rfid.PICC_ReadCardSerial() == true)
        {
            if (rc522_format_uid(
                    g_rfid.uid.uidByte,
                    (uint8_t)g_rfid.uid.size,
                    g_uid_text,
                    RC522_UID_TEXT_CAPACITY) != 0U)
            {
                (void)Serial.print(F("UID: "));
                (void)Serial.println(g_uid_text);
            }
            else
            {
                (void)Serial.println(F("UID format error."));
            }

            g_rfid.PICC_HaltA();
            g_rfid.PCD_StopCrypto1();
            delay(SCAN_DELAY_MS);
        }
        else
        {
            (void)Serial.println(F("Card detected, UID read failed."));
        }
    }
}
