#include "protocol.h"

static uint8_t rxBuf[PROTO_REQUEST_LEN];
static uint8_t rxLen = 0U;

void protocolInit(uint32_t baudRate)
{
    Serial.begin(baudRate);
    rxLen = 0U;
}

uint8_t protocolCrc8(const uint8_t *data, uint8_t len)
{
    uint8_t crc = 0x00U;
    for (uint8_t i = 0U; i < len; i++) {
        crc ^= data[i];
        for (uint8_t bit = 0U; bit < 8U; bit++) {
            if ((crc & 0x80U) != 0U) {
                crc = (uint8_t)((crc << 1U) ^ 0x07U);
            } else {
                crc = (uint8_t)(crc << 1U);
            }
        }
    }
    return crc;
}

bool protocolPollRequest(ProtocolRequest &outReq)
{
    while (Serial.available() > 0) {
        uint8_t b = (uint8_t)Serial.read();

        if (rxLen == 0U) {
            if (b != PROTO_REQUEST_START) {
                continue;
            }
            rxBuf[0] = b;
            rxLen = 1U;
            continue;
        }

        rxBuf[rxLen++] = b;
        if (rxLen == PROTO_REQUEST_LEN) {
            uint8_t expected = protocolCrc8(rxBuf, PROTO_REQUEST_LEN - 1U);
            if (expected == rxBuf[PROTO_REQUEST_LEN - 1U]) {
                outReq.seq = rxBuf[1];
                outReq.cmd = rxBuf[2];
                outReq.arg = rxBuf[3];
                rxLen = 0U;
                return true;
            }

            uint8_t shift = 1U;
            while ((shift < PROTO_REQUEST_LEN) && (rxBuf[shift] != PROTO_REQUEST_START)) {
                shift++;
            }
            if (shift < PROTO_REQUEST_LEN) {
                uint8_t remain = PROTO_REQUEST_LEN - shift;
                for (uint8_t i = 0U; i < remain; i++) {
                    rxBuf[i] = rxBuf[shift + i];
                }
                rxLen = remain;
            } else {
                rxLen = 0U;
            }
        }
    }
    return false;
}

void protocolSendReply(uint8_t seq, uint8_t result, uint8_t lockState, uint8_t remainingSec)
{
    uint8_t frame[PROTO_REPLY_LEN];
    frame[0] = PROTO_REPLY_START;
    frame[1] = seq;
    frame[2] = result;
    frame[3] = lockState;
    frame[4] = remainingSec;
    frame[5] = protocolCrc8(frame, PROTO_REPLY_LEN - 1U);
    Serial.write(frame, PROTO_REPLY_LEN);
}

void protocolSendCard(uint8_t seq, uint8_t purpose, const uint8_t *uid, uint8_t uidLen)
{
    uint8_t frame[PROTO_CARD_LEN];
    frame[0] = PROTO_CARD_START;
    frame[1] = seq;
    frame[2] = purpose;
    frame[3] = uidLen;
    for (uint8_t i = 0U; i < 10U; i++) {
        frame[4U + i] = (i < uidLen) ? uid[i] : 0x00U;
    }
    frame[14] = protocolCrc8(frame, PROTO_CARD_LEN - 1U);
    Serial.write(frame, PROTO_CARD_LEN);
}
