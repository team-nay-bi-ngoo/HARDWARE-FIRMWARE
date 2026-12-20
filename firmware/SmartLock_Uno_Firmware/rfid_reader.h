/**
 * @file rfid_reader.h
 * @brief MFRC522 SPI reader with deduplication and registration mode (MISRA C:2012 compliant).
 */

#ifndef SMARTLOCK_RFID_READER_H
#define SMARTLOCK_RFID_READER_H

#include "protocol.h"

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    uint8_t seq;
    uint8_t purpose;
    uint8_t uid_len;
    uint8_t uid[PROTO_UID_MAX_LEN];
} RfidEvent_t;

void rfid_init(void);

void rfid_set_registration(uint8_t seq, uint8_t seconds, uint32_t now_ms);

bool rfid_poll_card(uint8_t last_seq, uint32_t now_ms, RfidEvent_t * const out_event);

#ifdef __cplusplus
}
#endif

#endif /* SMARTLOCK_RFID_READER_H */
