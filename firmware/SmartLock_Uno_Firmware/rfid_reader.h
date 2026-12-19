#ifndef SMARTLOCK_RFID_READER_H
#define SMARTLOCK_RFID_READER_H

#include <Arduino.h>
#include <stdint.h>

struct RfidEvent {
    uint8_t seq;
    uint8_t purpose;
    uint8_t uidLen;
    uint8_t uid[10];
};

void rfidInit(uint8_t ssPin, uint8_t rstPin);
void rfidSetRegistration(uint8_t seq, uint8_t seconds, uint32_t now);
bool rfidPollCard(uint8_t lastSeq, uint32_t now, RfidEvent &outEvent);

#endif /* SMARTLOCK_RFID_READER_H */
