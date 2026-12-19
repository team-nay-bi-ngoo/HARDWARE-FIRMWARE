#include "lock_control.h"
#include "config.h"
#include "protocol.h"
#include <Servo.h>

static Servo lockServo;

static uint8_t  currentState     = PROTO_STATE_LOCKED;
static uint32_t unlockedAtMs     = 0UL;
static uint32_t unlockDurationMs = 0UL;

static bool     hasHeartbeat     = false;
static uint32_t lastHeartbeatMs  = 0UL;

void lockInit(uint8_t servoPin)
{
    lockServo.attach(servoPin);
    lockNow();
}

void lockNow(void)
{
    lockServo.write(SERVO_LOCKED_DEG);
    currentState = PROTO_STATE_LOCKED;
    unlockDurationMs = 0UL;
}

void lockUnlockFor(uint8_t seconds, uint32_t now)
{
    lockServo.write(SERVO_UNLOCKED_DEG);
    currentState = PROTO_STATE_UNLOCKED;
    unlockedAtMs = now;
    unlockDurationMs = (uint32_t)seconds * 1000UL;
}

void lockFeedWatchdog(uint32_t now)
{
    hasHeartbeat = true;
    lastHeartbeatMs = now;
}

bool lockUpdate(uint32_t now)
{
    if (currentState != PROTO_STATE_UNLOCKED) {
        return false;
    }

    bool timerExpired = (now - unlockedAtMs) >= unlockDurationMs;
    bool watchdogExpired = hasHeartbeat && ((now - lastHeartbeatMs) >= WATCHDOG_TIMEOUT_MS);
    if (timerExpired || watchdogExpired) {
        lockNow();
        return true;
    }
    return false;
}

uint8_t lockGetState(void)
{
    return currentState;
}

uint8_t lockGetRemainingSec(uint32_t now)
{
    if (currentState != PROTO_STATE_UNLOCKED) {
        return 0U;
    }
    uint32_t elapsed = now - unlockedAtMs;
    if (elapsed >= unlockDurationMs) {
        return 0U;
    }
    uint32_t remSec = ((unlockDurationMs - elapsed) + 999UL) / 1000UL;
    return (remSec > 255UL) ? 255U : (uint8_t)remSec;
}
