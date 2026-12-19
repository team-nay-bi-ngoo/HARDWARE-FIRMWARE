#ifndef SMARTLOCK_PROTOCOL_H
#define SMARTLOCK_PROTOCOL_H

#include <Arduino.h>
#include <stdint.h>

/* Frame markers & lengths (Smart-Lock-Brain PLAN.md §10.4) */
static const uint8_t PROTO_REQUEST_START = 0xA6U;
static const uint8_t PROTO_REPLY_START   = 0x6AU;
static const uint8_t PROTO_CARD_START    = 0x6BU;
static const uint8_t PROTO_REQUEST_LEN   = 5U;
static const uint8_t PROTO_REPLY_LEN     = 6U;
static const uint8_t PROTO_CARD_LEN      = 15U;

/* Command codes (Jetson -> Uno) */
static const uint8_t PROTO_CMD_LOCK     = 0x01U;
static const uint8_t PROTO_CMD_UNLOCK   = 0x02U;
static const uint8_t PROTO_CMD_STATUS   = 0x03U;
static const uint8_t PROTO_CMD_REGISTER = 0x04U;

/* Result codes (Uno -> Jetson) */
static const uint8_t PROTO_RES_OK       = 0x00U;
static const uint8_t PROTO_RES_REJECTED = 0x01U;
static const uint8_t PROTO_RES_EVENT    = 0x02U;
static const uint8_t PROTO_RES_FAULT    = 0x03U;

/* Lock states */
static const uint8_t PROTO_STATE_LOCKED   = 0x00U;
static const uint8_t PROTO_STATE_UNLOCKED = 0x01U;

/* Card read purpose */
static const uint8_t PROTO_PURPOSE_NORMAL       = 0x00U;
static const uint8_t PROTO_PURPOSE_REGISTRATION = 0x01U;

struct ProtocolRequest {
    uint8_t seq;
    uint8_t cmd;
    uint8_t arg;
};

void protocolInit(uint32_t baudRate);
uint8_t protocolCrc8(const uint8_t *data, uint8_t len);
bool protocolPollRequest(ProtocolRequest &outReq);
void protocolSendReply(uint8_t seq, uint8_t result, uint8_t lockState, uint8_t remainingSec);
void protocolSendCard(uint8_t seq, uint8_t purpose, const uint8_t *uid, uint8_t uidLen);

#endif /* SMARTLOCK_PROTOCOL_H */
