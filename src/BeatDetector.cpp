#include "BeatDetector.h"

#include <algorithm>
#include <cmath>

namespace {

constexpr uint16_t kMinPeakToPeak = 45;
constexpr float kBaselineRms = 30.0f;
constexpr float kMinRollingRms = 35.0f;
constexpr float kMinBeatRms = 65.0f;
constexpr uint32_t kRefractoryMs = 220u;
constexpr uint32_t kMusicConfirmWindowMs = 1500u;
constexpr uint32_t kMusicHoldMs = 2500u;

float clampFloat(float val, float lo, float hi, float fallback) {
    if (!std::isfinite(val)) {
        return fallback;
    }
    if (val < lo) {
        return lo;
    }
    if (val > hi) {
        return hi;
    }
    return val;
}

}  // namespace

BeatResult BeatDetector::processBlock(const uint16_t* samples,
                                      size_t count,
                                      float sensitivity,
                                      uint32_t nowMs) {
    if (hasBeat_ && static_cast<uint32_t>(nowMs - lastBeatMs_) >= kMusicHoldMs) {
        hasBeat_ = false;
        musicConfirmed_ = false;
    }

    if (samples == nullptr || count == 0) {
        return {0.0f, false, musicConfirmed_};
    }

    const float sens = clampFloat(sensitivity, 0.2f, 3.0f, 1.0f);

    uint16_t minVal = samples[0];
    uint16_t maxVal = samples[0];
    uint64_t sum = 0;
    for (size_t i = 0; i < count; ++i) {
        const uint16_t s = samples[i];
        if (s < minVal) {
            minVal = s;
        }
        if (s > maxVal) {
            maxVal = s;
        }
        sum += s;
    }

    const uint16_t peakToPeak = static_cast<uint16_t>(maxVal - minVal);
    if (peakToPeak < kMinPeakToPeak) {
        rollingAvg_ = std::max(kBaselineRms, rollingAvg_ * 0.9f);
        return {0.0f, false, musicConfirmed_};
    }

    const float mean = static_cast<float>(sum) / static_cast<float>(count);
    double sumSq = 0.0;
    for (size_t i = 0; i < count; ++i) {
        const float diff = static_cast<float>(samples[i]) - mean;
        sumSq += static_cast<double>(diff) * static_cast<double>(diff);
    }
    const float rms = std::sqrt(static_cast<float>(sumSq / static_cast<double>(count)));

    const float level = clampFloat((rms * sens) / 512.0f, 0.0f, 1.0f, 0.0f);
    const float threshold = clampFloat(1.4f / sens, 1.15f, 3.0f, 1.4f);
    const float minRms = std::max(30.0f, kMinBeatRms / sens);

    const bool refractoryOk =
        !hasBeat_ || (static_cast<uint32_t>(nowMs - lastBeatMs_) >= kRefractoryMs);

    bool beat = false;
    if (refractoryOk && rms > rollingAvg_ * threshold && rms >= minRms) {
        beat = true;
        if (hasBeat_ && static_cast<uint32_t>(nowMs - lastBeatMs_) <= kMusicConfirmWindowMs) {
            musicConfirmed_ = true;
        }
        hasBeat_ = true;
        lastBeatMs_ = nowMs;
    }

    rollingAvg_ = std::max(kMinRollingRms, 0.85f * rollingAvg_ + 0.15f * rms);

    return {level, beat, musicConfirmed_};
}
