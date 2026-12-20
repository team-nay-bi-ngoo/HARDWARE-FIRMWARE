/**
 * @file protocol.h
 * @brief Binary USB Serial protocol with CRC-8 (MISRA C:2012 compliant).
 */

#ifndef SMARTLOCK_PROTOCOL_H
#define SMARTLOCK_PROTOCOL_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Frame start markers and fixed lengths (bytes) */
#define PROTO_REQUEST_START        (0xA6U)
#define PROTO_REPLY_START          (0x6AU)
#define PROTO_CARD_START           (0x6BU)
#define PROTO_REQUEST_LEN          (5U)
#define PROTO_REPLY_LEN            (6U)
#define PROTO_CARD_LEN             (15U)
#define PROTO_UID_MAX_LEN          (10U)

/* Command codes (Jetson -> Uno) */
#define PROTO_CMD_LOCK             (0x01U)
#define PROTO_CMD_UNLOCK           (0x02U)
#define PROTO_CMD_STATUS           (0x03U)
#define PROTO_CMD_REGISTER         (0x04U)

/* Result codes (Uno -> Jetson) */
#define PROTO_RES_OK               (0x00U)
#define PROTO_RES_REJECTED         (0x01U)
#define PROTO_RES_EVENT            (0x02U)
#define PROTO_RES_FAULT            (0x03U)

/* Lock state codes */
#define PROTO_STATE_LOCKED         (0x00U)
#define PROTO_STATE_UNLOCKED       (0x01U)

/* Card purpose codes */
#define PROTO_PURPOSE_NORMAL       (0x00U)
#define PROTO_PURPOSE_REGISTRATION (0x01U)

/* CRC-8 parameters: polynomial 0x07, init 0x00, no reflection, no final XOR */
#define PROTO_CRC8_POLY            (0x07U)
#define PROTO_CRC8_INIT            (0x00U)
#define PROTO_CRC8_MSB_MASK        (0x80U)

typedef struct
{
    uint8_t seq;
    uint8_t cmd;
    uint8_t arg;
} ProtocolRequest_t;

void protocol_init(uint32_t baud_rate);

uint8_t protocol_crc8(const uint8_t * const data, uint8_t len);

bool protocol_poll_request(ProtocolRequest_t * const out_req);

void protocol_send_reply(
    uint8_t seq,
    uint8_t result,
    uint8_t lock_state,
    uint8_t remaining_sec);

void protocol_send_card(
    uint8_t seq,
    uint8_t purpose,
    const uint8_t * const uid,
    uint8_t uid_len);

#ifdef __cplusplus
}
#endif

#endif /* SMARTLOCK_PROTOCOL_H */
