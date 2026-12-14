#include "ConfigModel.h"

#include <cmath>
#include <cstddef>
#include <cstring>

namespace {

void copyStringSafe(char* dst, size_t dstSize, const char* src) {
    if (dstSize == 0) {
        return;
    }
    std::strncpy(dst, src, dstSize - 1);
    dst[dstSize - 1] = '\0';
}

float clampFloat(float value, float minVal, float maxVal, float fallback) {
    if (!std::isfinite(value)) {
        return fallback;
    }
    if (value < minVal) {
        return minVal;
    }
    if (value > maxVal) {
        return maxVal;
    }
    return value;
}

float finiteOrDefault(float value, float fallback) {
    return std::isfinite(value) ? value : fallback;
}

}  // namespace

DottieConfig makeDefaultConfig() {
    DottieConfig cfg{};
    copyStringSafe(cfg.apSsid, sizeof(cfg.apSsid), "Dottie");
    cfg.apPass[0] = '\0';
    cfg.staSsid[0] = '\0';
    cfg.staPass[0] = '\0';
    cfg.otaCheckUrl[0] = '\0';

    cfg.mode = DisplayMode::Companion;
    cfg.dimMode = DimMode::Manual;
    cfg.manualNight = false;
    cfg.dayBrightness = 220;
    cfg.nightBrightness = 60;
    cfg.theme = ThemeId::CyberCyan;
    cfg.faceStyle = FaceStyle::Buddy;
    cfg.rotation = 0;
    cfg.autoOffMinutes = 5;

    cfg.brakeThresholdG = 0.45f;
    cfg.accelThresholdG = 0.40f;
    cfg.cornerThresholdG = 0.45f;
    cfg.flipLon = false;
    cfg.flipLat = false;
    cfg.calBaseX = 0.0f;
    cfg.calBaseY = 0.0f;
    cfg.calBaseZ = 1.0f;

    cfg.danceEnabled = true;
    cfg.micSensitivity = 1.0f;

    cfg.speedUnit = SpeedUnit::Mph;
    cfg.highwayThresholdKmh = 96.5f;
    cfg.buzzerEnabled = true;

    return cfg;
}

void sanitizeConfig(DottieConfig& cfg) {
    cfg.apSsid[sizeof(cfg.apSsid) - 1] = '\0';
    cfg.apPass[sizeof(cfg.apPass) - 1] = '\0';
    cfg.staSsid[sizeof(cfg.staSsid) - 1] = '\0';
    cfg.staPass[sizeof(cfg.staPass) - 1] = '\0';
    cfg.otaCheckUrl[sizeof(cfg.otaCheckUrl) - 1] = '\0';

    if (cfg.apSsid[0] == '\0') {
        copyStringSafe(cfg.apSsid, sizeof(cfg.apSsid), "Dottie");
    }

    if (static_cast<uint8_t>(cfg.mode) > static_cast<uint8_t>(DisplayMode::Speedometer)) {
        cfg.mode = DisplayMode::Companion;
    }
    if (static_cast<uint8_t>(cfg.dimMode) > static_cast<uint8_t>(DimMode::AutoGps)) {
        cfg.dimMode = DimMode::Manual;
    }
    if (static_cast<uint8_t>(cfg.theme) > static_cast<uint8_t>(ThemeId::Amber)) {
        cfg.theme = ThemeId::CyberCyan;
    }
    if (static_cast<uint8_t>(cfg.faceStyle) > static_cast<uint8_t>(FaceStyle::Buddy)) {
        cfg.faceStyle = FaceStyle::Buddy;
    }
    if (static_cast<uint8_t>(cfg.speedUnit) > static_cast<uint8_t>(SpeedUnit::Kmh)) {
        cfg.speedUnit = SpeedUnit::Mph;
    }

    if (cfg.dayBrightness < 15) {
        cfg.dayBrightness = 15;
    }
    if (cfg.nightBrightness < 5) {
        cfg.nightBrightness = 5;
    }
    if (cfg.rotation > 3) {
        cfg.rotation = 3;
    }
    if (cfg.autoOffMinutes > 60u) {
        cfg.autoOffMinutes = 60u;
    }

    cfg.brakeThresholdG = clampFloat(cfg.brakeThresholdG, 0.15f, 2.5f, 0.45f);
    cfg.accelThresholdG = clampFloat(cfg.accelThresholdG, 0.15f, 2.5f, 0.40f);
    cfg.cornerThresholdG = clampFloat(cfg.cornerThresholdG, 0.15f, 2.5f, 0.45f);

    cfg.calBaseX = finiteOrDefault(cfg.calBaseX, 0.0f);
    cfg.calBaseY = finiteOrDefault(cfg.calBaseY, 0.0f);
    cfg.calBaseZ = finiteOrDefault(cfg.calBaseZ, 1.0f);

    cfg.micSensitivity = clampFloat(cfg.micSensitivity, 0.2f, 3.0f, 1.0f);
    cfg.highwayThresholdKmh = clampFloat(cfg.highwayThresholdKmh, 30.0f, 250.0f, 96.5f);
}
