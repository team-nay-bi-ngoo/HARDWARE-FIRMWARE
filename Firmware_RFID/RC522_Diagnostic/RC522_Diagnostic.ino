#include <SPI.h>
#include <MFRC522.h>

constexpr byte RC522_SS_PIN = 10U;
constexpr byte RC522_RST_PIN = 9U;

MFRC522 reader(RC522_SS_PIN, RC522_RST_PIN);

static void print_hex_byte(byte value)
{
    if (value < 0x10U)
    {
        Serial.print('0');
    }
    Serial.print(value, HEX);
}

void setup()
{
    Serial.begin(9600);
    SPI.begin();
    reader.PCD_Init();
    delay(50U);

    Serial.println(F("RC522 diagnostic"));
    Serial.print(F("Version="));
    print_hex_byte(reader.PCD_ReadRegister(MFRC522::VersionReg));
    Serial.println();
    Serial.println(F("Tap a 13.56 MHz ISO14443A card/tag."));
}

void loop()
{
    if (!reader.PICC_IsNewCardPresent())
    {
        return;
    }

    if (!reader.PICC_ReadCardSerial())
    {
        Serial.println(F("Card detected, but UID read failed."));
        return;
    }

    Serial.print(F("UID: "));
    for (byte index = 0U; index < reader.uid.size; index++)
    {
        print_hex_byte(reader.uid.uidByte[index]);
        if (index + 1U < reader.uid.size)
        {
            Serial.print(' ');
        }
    }
    Serial.println();

    reader.PICC_HaltA();
    reader.PCD_StopCrypto1();
    delay(500U);
}
