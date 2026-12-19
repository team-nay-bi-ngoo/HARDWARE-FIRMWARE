/*
 * SmartLock_Uno_Firmware.ino
 * Modular Entry Point for Arduino Uno Lock Controller
 */

#include "config.h"
#include "protocol.h"
#include "lock_control.h"
#include "rfid_reader.h"

static uint8_t lastSeq = 0U;

static void dispatchRequest(const ProtocolRequest &req, uint32_t now)
{
    lastSeq = req.seq;
    lockFeedWatchdog(now);

    uint8_t result = PROTO_RES_OK;

    if (req.cmd == PROTO_CMD_UNLOCK) {
        if ((req.arg >= 1U) && (req.arg <= MAX_UNLOCK_S)) {
            lockUnlockFor(req.arg, false, now);
        } else {
            result = PROTO_RES_REJECTED;
        }
    } else if (req.cmd == PROTO_CMD_LOCK) {
        if (req.arg == 0U) {
            lockNow();
        } else {
            result = PROTO_RES_REJECTED;
        }
    } else if (req.cmd == PROTO_CMD_STATUS) {
        if (req.arg != 0U) {
            result = PROTO_RES_REJECTED;
        }
    } else if (req.cmd == PROTO_CMD_REGISTER) {
        if (req.arg <= MAX_REGISTER_S) {
            rfidSetRegistration(req.seq, req.arg, now);
        } else {
            result = PROTO_RES_REJECTED;
        }
    } else {
        result = PROTO_RES_REJECTED;
    }

    protocolSendReply(req.seq, result, lockGetState(), lockGetRemainingSec(now));
}

void setup(void)
{
    protocolInit(SERIAL_BAUD_RATE);
    rfidInit(PIN_RC522_SS, PIN_RC522_RST);
    lockInit(PIN_SERVO, PIN_EXIT_BUTTON);
}

void loop(void)
{
    uint32_t now = millis();

    ProtocolRequest req;
    if (protocolPollRequest(req)) {
        dispatchRequest(req, now);
    }

    if (lockUpdate(now)) {
        protocolSendReply(lastSeq, PROTO_RES_EVENT, lockGetState(), lockGetRemainingSec(now));
    }

    RfidEvent card;
    if (rfidPollCard(lastSeq, now, card)) {
        protocolSendCard(card.seq, card.purpose, card.uid, card.uidLen);
    }
}
