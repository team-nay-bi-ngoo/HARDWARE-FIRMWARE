/**
 * @file RC522_Diagnostic.ino
 * @brief MFRC522 diagnostic sketch (MISRA C:2012 compliant).
 */

#include <Arduino.h>
#include <SPI.h>
#include <MFRC522.h>
#include <stdint.h>

#define RC522_SS_PIN       (10U)
#define RC522_RST_PIN      (9U)
#define SERIAL_BAUD_RATE   (9600UL)
#define INIT_DELAY_MS      (50UL)
#define SCAN_DELAY_MS      (500UL)

static MFRC522 g_reader(RC522_SS_PIN, RC522_RST_PIN);

static void print_hex_byte(uint8_t value)
{
    if (value < 0x10U)
    {
        (void)Serial.print('0');
    }
    (void)Serial.print(value, HEX);
}

void setup(void)
{
    uint8_t version_reg;

    Serial.begin(SERIAL_BAUD_RATE);
    SPI.begin();
    g_reader.PCD_Init();
    delay(INIT_DELAY_MS);

    version_reg = (uint8_t)g_reader.PCD_ReadRegister(MFRC522::VersionReg);
    (void)Serial.println(F("RC522 diagnostic"));
    (void)Serial.print(F("Version="));
    print_hex_byte(version_reg);
    (void)Serial.println();
    (void)Serial.println(F("Tap a 13.56 MHz ISO14443A card/tag."));
}

void loop(void)
{
    uint8_t index;
    uint8_t uid_size;

    if (g_reader.PICC_IsNewCardPresent() == true)
    {
        if (g_reader.PICC_ReadCardSerial() == true)
        {
            uid_size = (uint8_t)g_reader.uid.size;
            (void)Serial.print(F("UID: "));
            for (index = 0U; index < uid_size; index++)
            {
                print_hex_byte((uint8_t)g_reader.uid.uidByte[index]);
                if ((uint8_t)(index + 1U) < uid_size)
                {
                    (void)Serial.print(' ');
                }
            }
            (void)Serial.println();

            g_reader.PICC_HaltA();
            g_reader.PCD_StopCrypto1();
            delay(SCAN_DELAY_MS);
        }
        else
        {
            (void)Serial.println(F("Card detected, but UID read failed."));
        }
    }
}
