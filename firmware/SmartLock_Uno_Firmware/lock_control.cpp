/**
 * @file lock_control.cpp
 * @brief Servo MG90S lock control implementation (MISRA C:2012 compliant).
 */

#include "lock_control.h"
#include "config.h"
#include "protocol.h"

#include <Servo.h>

static Servo    g_lock_servo;
static uint8_t  g_current_state      = PROTO_STATE_LOCKED;
static uint32_t g_unlocked_at_ms     = 0UL;
static uint32_t g_unlock_duration_ms = 0UL;
static bool     g_has_heartbeat      = false;
static uint32_t g_last_heartbeat_ms  = 0UL;

void lock_init(uint8_t servo_pin)
{
    (void)g_lock_servo.attach((int)servo_pin);
    lock_now();
}

void lock_now(void)
{
    g_lock_servo.write((int)SERVO_LOCKED_DEG);
    g_current_state = PROTO_STATE_LOCKED;
    g_unlock_duration_ms = 0UL;
}

void lock_unlock_for(uint8_t seconds, uint32_t now_ms)
{
    g_lock_servo.write((int)SERVO_UNLOCKED_DEG);
    g_current_state = PROTO_STATE_UNLOCKED;
    g_unlocked_at_ms = now_ms;
    g_unlock_duration_ms = (uint32_t)seconds * MS_PER_SECOND;
}

void lock_feed_watchdog(uint32_t now_ms)
{
    g_has_heartbeat = true;
    g_last_heartbeat_ms = now_ms;
}

bool lock_update(uint32_t now_ms)
{
    bool state_changed = false;
    bool timer_expired;
    bool watchdog_expired;

    if (g_current_state == PROTO_STATE_UNLOCKED)
    {
        timer_expired = ((uint32_t)(now_ms - g_unlocked_at_ms) >= g_unlock_duration_ms);
        watchdog_expired = (g_has_heartbeat == true) &&
                           ((uint32_t)(now_ms - g_last_heartbeat_ms) >= WATCHDOG_TIMEOUT_MS);

        if ((timer_expired == true) || (watchdog_expired == true))
        {
            lock_now();
            state_changed = true;
        }
    }

    return state_changed;
}

uint8_t lock_get_state(void)
{
    return g_current_state;
}

uint8_t lock_get_remaining_sec(uint32_t now_ms)
{
    uint8_t remaining_sec = 0U;
    uint32_t elapsed_ms;
    uint32_t rem_calc;

    if (g_current_state == PROTO_STATE_UNLOCKED)
    {
        elapsed_ms = (uint32_t)(now_ms - g_unlocked_at_ms);
        if (elapsed_ms < g_unlock_duration_ms)
        {
            rem_calc = ((g_unlock_duration_ms - elapsed_ms) + MS_ROUND_UP_OFFSET) / MS_PER_SECOND;
            if (rem_calc > MAX_REMAINING_S)
            {
                remaining_sec = (uint8_t)MAX_REMAINING_S;
            }
            else
            {
                remaining_sec = (uint8_t)rem_calc;
            }
        }
    }

    return remaining_sec;
}
