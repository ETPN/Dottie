#include "AutoSleepTracker.h"

#include <cmath>

void AutoSleepTracker::reset(uint32_t nowMs) {
    lastActivityMs_ = nowMs;
    initialized_ = true;
    screenOff_ = false;
}

void AutoSleepTracker::notifyActivity(uint32_t nowMs) {
    lastActivityMs_ = nowMs;
    initialized_ = true;
    screenOff_ = false;
}

bool AutoSleepTracker::update(const SensorSnapshot& snap, uint16_t autoOffMinutes, uint32_t nowMs) {
    if (!initialized_) {
        reset(nowMs);
        return false;
    }

    if (autoOffMinutes == 0u) {
        screenOff_ = false;
        return false;
    }

    const bool hasActivity =
        snap.simActive ||
        (snap.imuPresent && (std::fabs(snap.lonG) >= 0.08f || std::fabs(snap.latG) >= 0.08f)) ||
        (snap.gpsFix && snap.speedKmh >= 3.0f) ||
        (snap.micPresent && (snap.musicActive || snap.micLevel >= 0.35f));

    if (hasActivity) {
        lastActivityMs_ = nowMs;
        screenOff_ = false;
        return false;
    }

    const uint32_t timeoutMs = static_cast<uint32_t>(autoOffMinutes) * 60000u;
    screenOff_ = ((nowMs - lastActivityMs_) >= timeoutMs);
    return screenOff_;
}
