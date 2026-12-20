/**
 * @file rfid_reader.cpp
 * @brief MFRC522 SPI reader implementation (MISRA C:2012 compliant).
 */

#include "rfid_reader.h"
#include "config.h"

#include <SPI.h>
#include <MFRC522.h>
#include <stddef.h>

static MFRC522  g_rfid(PIN_RC522_SS, PIN_RC522_RST);

static bool     g_register_active      = false;
static uint8_t  g_register_seq         = 0U;
static uint32_t g_register_start_ms    = 0UL;
static uint32_t g_register_duration_ms = 0UL;

static uint8_t  g_last_uid[PROTO_UID_MAX_LEN];
static uint8_t  g_last_uid_len         = 0U;
static uint32_t g_last_card_read_ms    = 0UL;

static bool rfid_is_valid_uid_len(uint8_t len)
{
    bool valid = ((len == 4U) || (len == 7U) || (len == 10U));
    return valid;
}

static bool rfid_is_same_recent_card(
    const uint8_t * const uid,
    uint8_t len,
    uint32_t now_ms)
{
    bool is_same = false;
    uint8_t idx;

    if ((uid != NULL) &&
        (len == g_last_uid_len) &&
        ((uint32_t)(now_ms - g_last_card_read_ms) < CARD_DEDUP_MS))
    {
        is_same = true;
        for (idx = 0U; idx < len; idx++)
        {
            if (uid[idx] != g_last_uid[idx])
            {
                is_same = false;
            }
        }
    }

    return is_same;
}

void rfid_init(void)
{
    SPI.begin();
    g_rfid.PCD_Init();
    g_register_active = false;
    g_last_uid_len = 0U;
}

void rfid_set_registration(uint8_t seq, uint8_t seconds, uint32_t now_ms)
{
    if (seconds == 0U)
    {
        g_register_active = false;
    }
    else
    {
        g_register_active = true;
        g_register_seq = seq;
        g_register_start_ms = now_ms;
        g_register_duration_ms = (uint32_t)seconds * MS_PER_SECOND;
    }
}

bool rfid_poll_card(uint8_t last_seq, uint32_t now_ms, RfidEvent_t * const out_event)
{
    bool ready = false;
    uint8_t uid_len;
    uint8_t idx;

    if ((g_register_active == true) &&
        ((uint32_t)(now_ms - g_register_start_ms) >= g_register_duration_ms))
    {
        g_register_active = false;
    }

    if ((out_event != NULL) && (g_rfid.PICC_IsNewCardPresent() == true))
    {
        if (g_rfid.PICC_ReadCardSerial() == true)
        {
            uid_len = (uint8_t)g_rfid.uid.size;
            if ((rfid_is_valid_uid_len(uid_len) == true) &&
                (rfid_is_same_recent_card(g_rfid.uid.uidByte, uid_len, now_ms) == false))
            {
                for (idx = 0U; idx < uid_len; idx++)
                {
                    g_last_uid[idx] = g_rfid.uid.uidByte[idx];
                    out_event->uid[idx] = g_rfid.uid.uidByte[idx];
                }
                g_last_uid_len = uid_len;
                g_last_card_read_ms = now_ms;
                out_event->uid_len = uid_len;

                if (g_register_active == true)
                {
                    out_event->seq = g_register_seq;
                    out_event->purpose = PROTO_PURPOSE_REGISTRATION;
                    g_register_active = false;
                }
                else
                {
                    out_event->seq = last_seq;
                    out_event->purpose = PROTO_PURPOSE_NORMAL;
                }

                ready = true;
            }

            g_rfid.PICC_HaltA();
            g_rfid.PCD_StopCrypto1();
        }
    }

    return ready;
}
