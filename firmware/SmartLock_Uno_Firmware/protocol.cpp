/**
 * @file protocol.cpp
 * @brief Binary USB Serial protocol implementation (MISRA C:2012 compliant).
 */

#include "protocol.h"

#include <Arduino.h>
#include <stddef.h>

static uint8_t g_rx_buf[PROTO_REQUEST_LEN];
static uint8_t g_rx_len = 0U;

static void protocol_resync_buffer(void)
{
    uint8_t shift = 1U;
    uint8_t remain;
    uint8_t idx;

    while ((shift < PROTO_REQUEST_LEN) && (g_rx_buf[shift] != PROTO_REQUEST_START))
    {
        shift++;
    }

    if (shift < PROTO_REQUEST_LEN)
    {
        remain = (uint8_t)(PROTO_REQUEST_LEN - shift);
        for (idx = 0U; idx < remain; idx++)
        {
            g_rx_buf[idx] = g_rx_buf[shift + idx];
        }
        g_rx_len = remain;
    }
    else
    {
        g_rx_len = 0U;
    }
}

void protocol_init(uint32_t baud_rate)
{
    Serial.begin(baud_rate);
    g_rx_len = 0U;
}

uint8_t protocol_crc8(const uint8_t * const data, uint8_t len)
{
    uint8_t crc = PROTO_CRC8_INIT;
    uint8_t idx;
    uint8_t bit;

    if (data != NULL)
    {
        for (idx = 0U; idx < len; idx++)
        {
            crc = (uint8_t)(crc ^ data[idx]);
            for (bit = 0U; bit < 8U; bit++)
            {
                if ((crc & PROTO_CRC8_MSB_MASK) != 0U)
                {
                    crc = (uint8_t)(((uint16_t)crc << 1U) ^ (uint16_t)PROTO_CRC8_POLY);
                }
                else
                {
                    crc = (uint8_t)((uint16_t)crc << 1U);
                }
            }
        }
    }

    return crc;
}

bool protocol_poll_request(ProtocolRequest_t * const out_req)
{
    bool frame_ready = false;
    int16_t raw_byte;
    uint8_t incoming;
    uint8_t expected_crc;

    if (out_req != NULL)
    {
        while ((Serial.available() > 0) && (frame_ready == false))
        {
            raw_byte = (int16_t)Serial.read();
            if (raw_byte >= 0)
            {
                incoming = (uint8_t)raw_byte;

                if (g_rx_len == 0U)
                {
                    if (incoming == PROTO_REQUEST_START)
                    {
                        g_rx_buf[0U] = incoming;
                        g_rx_len = 1U;
                    }
                }
                else
                {
                    g_rx_buf[g_rx_len] = incoming;
                    g_rx_len++;

                    if (g_rx_len == PROTO_REQUEST_LEN)
                    {
                        expected_crc = protocol_crc8(g_rx_buf, (uint8_t)(PROTO_REQUEST_LEN - 1U));
                        if (expected_crc == g_rx_buf[PROTO_REQUEST_LEN - 1U])
                        {
                            out_req->seq = g_rx_buf[1U];
                            out_req->cmd = g_rx_buf[2U];
                            out_req->arg = g_rx_buf[3U];
                            g_rx_len = 0U;
                            frame_ready = true;
                        }
                        else
                        {
                            protocol_resync_buffer();
                        }
                    }
                }
            }
        }
    }

    return frame_ready;
}

void protocol_send_reply(
    uint8_t seq,
    uint8_t result,
    uint8_t lock_state,
    uint8_t remaining_sec)
{
    uint8_t frame[PROTO_REPLY_LEN];

    frame[0U] = PROTO_REPLY_START;
    frame[1U] = seq;
    frame[2U] = result;
    frame[3U] = lock_state;
    frame[4U] = remaining_sec;
    frame[5U] = protocol_crc8(frame, (uint8_t)(PROTO_REPLY_LEN - 1U));

    (void)Serial.write(frame, (size_t)PROTO_REPLY_LEN);
}

void protocol_send_card(
    uint8_t seq,
    uint8_t purpose,
    const uint8_t * const uid,
    uint8_t uid_len)
{
    uint8_t frame[PROTO_CARD_LEN];
    uint8_t idx;

    if ((uid != NULL) && (uid_len <= PROTO_UID_MAX_LEN))
    {
        frame[0U] = PROTO_CARD_START;
        frame[1U] = seq;
        frame[2U] = purpose;
        frame[3U] = uid_len;

        for (idx = 0U; idx < PROTO_UID_MAX_LEN; idx++)
        {
            if (idx < uid_len)
            {
                frame[4U + idx] = uid[idx];
            }
            else
            {
                frame[4U + idx] = 0x00U;
            }
        }

        frame[14U] = protocol_crc8(frame, (uint8_t)(PROTO_CARD_LEN - 1U));
        (void)Serial.write(frame, (size_t)PROTO_CARD_LEN);
    }
}
