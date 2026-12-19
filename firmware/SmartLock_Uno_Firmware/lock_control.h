#ifndef SMARTLOCK_LOCK_CONTROL_H
#define SMARTLOCK_LOCK_CONTROL_H

#include <Arduino.h>
#include <stdint.h>

void lockInit(uint8_t servoPin, uint8_t exitBtnPin);
void lockNow(void);
void lockUnlockFor(uint8_t seconds, bool fromExitButton, uint32_t now);
void lockFeedWatchdog(uint32_t now);
bool lockUpdate(uint32_t now);
uint8_t lockGetState(void);
uint8_t lockGetRemainingSec(uint32_t now);

#endif /* SMARTLOCK_LOCK_CONTROL_H */
