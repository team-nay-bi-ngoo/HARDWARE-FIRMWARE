/**
 * @file config.h
 * @brief Hardware pinout and timing configuration (MISRA C:2012 compliant).
 *
 * Power architecture:
 *   - Jetson Nano supplies main power via USB to Arduino Uno.
 *   - MFRC522 RFID reader powered from Arduino Uno 3.3V pin.
 *   - MG90S servo powered from Arduino Uno 5V pin.
 */

#ifndef SMARTLOCK_CONFIG_H
#define SMARTLOCK_CONFIG_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Hardware pin assignments (Arduino Uno) */
#define PIN_RC522_SS         (10U)
#define PIN_RC522_RST        (9U)
#define PIN_SERVO            (6U)

/* Servo angles (degrees) */
#define SERVO_LOCKED_DEG     (0U)
#define SERVO_UNLOCKED_DEG   (90U)

/* Communication & timing constants */
#define SERIAL_BAUD_RATE     (115200UL)
#define WATCHDOG_TIMEOUT_MS  (2000UL)
#define CARD_DEDUP_MS        (1500UL)
#define MS_PER_SECOND        (1000UL)
#define MS_ROUND_UP_OFFSET   (999UL)

/* Protocol limits (Smart-Lock-Brain PLAN.md section 10.4) */
#define MAX_UNLOCK_S         (30U)
#define MAX_REGISTER_S       (60U)
#define MAX_REMAINING_S      (255UL)

#ifdef __cplusplus
}
#endif

#endif /* SMARTLOCK_CONFIG_H */
