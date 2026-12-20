/**
 * @file SmartLock_Uno_Firmware.ino
 * @brief Modular Arduino Uno Lock Controller entry point (MISRA C:2012 compliant).
 *
 * Modules:
 *   - config.h                       : Pinout, baud rate, timing macros
 *   - protocol.h / protocol.cpp      : Binary USB Serial protocol with CRC-8
 *   - lock_control.h / .cpp          : MG90S servo, 5 s auto-relock, 2 s watchdog
 *   - rfid_reader.h / .cpp           : MFRC522 SPI reader, dedup, Master-card registration
 */

#include "config.h"
#include "protocol.h"
#include "lock_control.h"
#include "rfid_reader.h"

#include <stddef.h>

static uint8_t g_last_seq = 0U;

static void dispatch_request(const ProtocolRequest_t * const req, uint32_t now_ms)
{
    uint8_t result = PROTO_RES_OK;

    if (req != NULL)
    {
        g_last_seq = req->seq;
        lock_feed_watchdog(now_ms);

        switch (req->cmd)
        {
            case PROTO_CMD_UNLOCK:
                if ((req->arg >= 1U) && (req->arg <= MAX_UNLOCK_S))
                {
                    lock_unlock_for(req->arg, now_ms);
                }
                else
                {
                    result = PROTO_RES_REJECTED;
                }
                break;

            case PROTO_CMD_LOCK:
                if (req->arg == 0U)
                {
                    lock_now();
                }
                else
                {
                    result = PROTO_RES_REJECTED;
                }
                break;

            case PROTO_CMD_STATUS:
                if (req->arg != 0U)
                {
                    result = PROTO_RES_REJECTED;
                }
                break;

            case PROTO_CMD_REGISTER:
                if (req->arg <= MAX_REGISTER_S)
                {
                    rfid_set_registration(req->seq, req->arg, now_ms);
                }
                else
                {
                    result = PROTO_RES_REJECTED;
                }
                break;

            default:
                result = PROTO_RES_REJECTED;
                break;
        }

        protocol_send_reply(
            req->seq,
            result,
            lock_get_state(),
            lock_get_remaining_sec(now_ms));
    }
}

void setup(void)
{
    protocol_init(SERIAL_BAUD_RATE);
    rfid_init();
    lock_init(PIN_SERVO);
}

void loop(void)
{
    uint32_t now_ms = (uint32_t)millis();
    ProtocolRequest_t req;
    RfidEvent_t card;

    if (protocol_poll_request(&req) == true)
    {
        dispatch_request(&req, now_ms);
    }

    if (lock_update(now_ms) == true)
    {
        protocol_send_reply(
            g_last_seq,
            PROTO_RES_EVENT,
            lock_get_state(),
            lock_get_remaining_sec(now_ms));
    }

    if (rfid_poll_card(g_last_seq, now_ms, &card) == true)
    {
        protocol_send_card(
            card.seq,
            card.purpose,
            card.uid,
            card.uid_len);
    }
}
