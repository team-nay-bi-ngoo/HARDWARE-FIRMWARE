/**
 * @file lock_control.h
 * @brief Servo MG90S actuator, 5 s auto-relock, and 2 s watchdog (MISRA C:2012 compliant).
 */

#ifndef SMARTLOCK_LOCK_CONTROL_H
#define SMARTLOCK_LOCK_CONTROL_H

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

void lock_init(uint8_t servo_pin);

void lock_now(void);

void lock_unlock_for(uint8_t seconds, uint32_t now_ms);

void lock_feed_watchdog(uint32_t now_ms);

bool lock_update(uint32_t now_ms);

uint8_t lock_get_state(void);

uint8_t lock_get_remaining_sec(uint32_t now_ms);

#ifdef __cplusplus
}
#endif

#endif /* SMARTLOCK_LOCK_CONTROL_H */
