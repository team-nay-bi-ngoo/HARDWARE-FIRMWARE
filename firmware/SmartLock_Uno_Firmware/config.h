#ifndef SMARTLOCK_CONFIG_H
#define SMARTLOCK_CONFIG_H

#include <Arduino.h>
#include <stdint.h>

/* ==================== Hardware Pinout (Arduino Uno) ====================
 * Power: Jetson Nano supplies main power via USB -> Arduino Uno
 *   - MFRC522 : VCC = 3.3V (Arduino Uno)
 *   - MG90S   : VCC = 5V   (Arduino Uno)
 */
static const uint8_t PIN_RC522_SS    = 10U;
static const uint8_t PIN_RC522_RST   = 9U;
static const uint8_t PIN_SERVO       = 6U;
static const uint8_t PIN_EXIT_BUTTON = 4U;

/* ==================== Servo & Timing Constants ==================== */
static const uint8_t  SERVO_LOCKED_DEG     = 0U;
static const uint8_t  SERVO_UNLOCKED_DEG   = 90U;
static const uint32_t SERIAL_BAUD_RATE     = 115200UL;
static const uint32_t WATCHDOG_TIMEOUT_MS  = 2000UL;
static const uint8_t  EXIT_UNLOCK_S        = 5U;
static const uint32_t EXIT_DEBOUNCE_MS     = 50UL;
static const uint32_t CARD_DEDUP_MS        = 1500UL;

/* ==================== Protocol Limits (PLAN.md §10.4) ==================== */
static const uint8_t MAX_UNLOCK_S   = 30U;
static const uint8_t MAX_REGISTER_S = 60U;

#endif /* SMARTLOCK_CONFIG_H */
