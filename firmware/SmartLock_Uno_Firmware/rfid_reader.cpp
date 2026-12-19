#include "rfid_reader.h"
#include "config.h"
#include "protocol.h"
#include <SPI.h>
#include <MFRC522.h>

static MFRC522 rfid(PIN_RC522_SS, PIN_RC522_RST);

static bool     registerActive     = false;
static uint8_t  registerSeq        = 0U;
static uint32_t registerStartMs    = 0UL;
static uint32_t registerDurationMs = 0UL;

static uint8_t  lastUid[10];
static uint8_t  lastUidLen         = 0U;
static uint32_t lastCardReadMs     = 0UL;

static bool isValidUidLength(uint8_t len)
{
    return (len == 4U) || (len == 7U) || (len == 10U);
}

static bool isSameRecentCard(const uint8_t *uid, uint8_t len, uint32_t now)
{
    if ((len != lastUidLen) || ((now - lastCardReadMs) >= CARD_DEDUP_MS)) {
        return false;
    }
    for (uint8_t i = 0U; i < len; i++) {
        if (uid[i] != lastUid[i]) {
            return false;
        }
    }
    return true;
}

void rfidInit(uint8_t ssPin, uint8_t rstPin)
{
    (void)ssPin;
    (void)rstPin;
    SPI.begin();
    rfid.PCD_Init();
    registerActive = false;
    lastUidLen = 0U;
}

void rfidSetRegistration(uint8_t seq, uint8_t seconds, uint32_t now)
{
    if (seconds == 0U) {
        registerActive = false;
    } else {
        registerActive = true;
        registerSeq = seq;
        registerStartMs = now;
        registerDurationMs = (uint32_t)seconds * 1000UL;
    }
}

bool rfidPollCard(uint8_t lastSeq, uint32_t now, RfidEvent &outEvent)
{
    if (registerActive && ((now - registerStartMs) >= registerDurationMs)) {
        registerActive = false;
    }

    if (!rfid.PICC_IsNewCardPresent()) {
        return false;
    }
    if (!rfid.PICC_ReadCardSerial()) {
        return false;
    }

    bool ready = false;
    uint8_t uidLen = rfid.uid.size;
    if (isValidUidLength(uidLen) && !isSameRecentCard(rfid.uid.uidByte, uidLen, now)) {
        for (uint8_t i = 0U; i < uidLen; i++) {
            lastUid[i] = rfid.uid.uidByte[i];
            outEvent.uid[i] = rfid.uid.uidByte[i];
        }
        lastUidLen = uidLen;
        lastCardReadMs = now;

        outEvent.uidLen = uidLen;
        if (registerActive) {
            outEvent.seq = registerSeq;
            outEvent.purpose = PROTO_PURPOSE_REGISTRATION;
            registerActive = false;
        } else {
            outEvent.seq = lastSeq;
            outEvent.purpose = PROTO_PURPOSE_NORMAL;
        }
        ready = true;
    }

    rfid.PICC_HaltA();
    rfid.PCD_StopCrypto1();
    return ready;
}
