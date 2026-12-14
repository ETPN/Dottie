#include "SensorHub.h"

#include <Arduino.h>
#include <Wire.h>
// platformio.ini defines TFT_* pin macros for TFT_eSPI; undefine them before Pins.h
#undef TFT_SCLK
#undef TFT_MOSI
#undef TFT_CS
#undef TFT_DC
#undef TFT_RST
#include "Pins.h"

namespace {

constexpr uint8_t kMpuAddrPrimary = 0x68;
constexpr uint8_t kMpuAddrSecondary = 0x69;
constexpr uint8_t kMpuRegPwrMgmt1 = 0x6B;
constexpr uint8_t kMpuRegAccelConfig = 0x1C;
constexpr uint8_t kMpuRegAccelXoutH = 0x3B;
constexpr float kMpuLsbPerG4g = 8192.0f;
constexpr uint16_t kI2cTimeoutMs = 50;

constexpr uint32_t kMicIntervalMs = 25;
constexpr size_t kMicSampleCount = 64;
constexpr size_t kMaxGpsBytesPerTick = 256;

constexpr uint32_t kBtnDebounceMs = 30;
constexpr uint32_t kBtnLongPressMs = 1200;
constexpr uint32_t kBtnDoublePressMs = 350;

}  // namespace

void SensorHub::begin(const DottieConfig& cfg) {
    baseSnap_ = SensorSnapshot{};
    snapshot_ = SensorSnapshot{};

    // IMU (I2C)
    Wire.begin(Pins::I2C_SDA, Pins::I2C_SCL);
    Wire.setTimeOut(kI2cTimeoutMs);
    imuFilter_.setCalibration(cfg.calBaseX, cfg.calBaseY, cfg.calBaseZ);
    baseSnap_.imuPresent = probeImu();

    // Mic (ADC1)
    analogReadResolution(12);
    analogSetPinAttenuation(Pins::MIC_ADC, ADC_11db);
    baseSnap_.micPresent = false;
    lastMicMs_ = 0;

    // GPS (UART2)
    Serial2.begin(9600, SERIAL_8N1, Pins::GPS_RX, Pins::GPS_TX);
    baseSnap_.gpsPresent = false;

    // Mode button
    pinMode(Pins::MODE_BTN, INPUT_PULLUP);
    const bool pressed = (digitalRead(Pins::MODE_BTN) == LOW);
    lastRawPressed_ = pressed;
    stablePressed_ = pressed;
    lastDebounceMs_ = millis();
    pressStartMs_ = lastDebounceMs_;
    longPressFired_ = false;
    pendingSingleClick_ = false;
}

void SensorHub::update(const DottieConfig& cfg, uint32_t nowMs) {
    updateImu(cfg);
    updateMic(cfg, nowMs);
    updateGps();

    snapshot_ = baseSnap_;
    simulator_.apply(snapshot_, nowMs);
}

const SensorSnapshot& SensorHub::snapshot() const {
    return snapshot_;
}

bool SensorHub::calibrateImuNow(DottieConfig& cfg) {
    if (!baseSnap_.imuPresent) {
        baseSnap_.imuPresent = probeImu();
        if (!baseSnap_.imuPresent) {
            return false;
        }
    }

    constexpr int kSamples = 20;
    float sumX = 0.0f;
    float sumY = 0.0f;
    float sumZ = 0.0f;
    int validCount = 0;

    for (int i = 0; i < kSamples; ++i) {
        float x = 0.0f;
        float y = 0.0f;
        float z = 0.0f;
        if (readRawImu(x, y, z)) {
            sumX += x;
            sumY += y;
            sumZ += z;
            ++validCount;
        }
        delay(5);
    }

    if (validCount == 0) {
        return false;
    }

    const float inv = 1.0f / static_cast<float>(validCount);
    imuFilter_.calibrate(sumX * inv, sumY * inv, sumZ * inv);
    cfg.calBaseX = imuFilter_.baseX();
    cfg.calBaseY = imuFilter_.baseY();
    cfg.calBaseZ = imuFilter_.baseZ();
    return true;
}

ButtonAction SensorHub::pollButton(uint32_t nowMs) {
    const bool rawPressed = (digitalRead(Pins::MODE_BTN) == LOW);
    if (rawPressed != lastRawPressed_) {
        lastRawPressed_ = rawPressed;
        lastDebounceMs_ = nowMs;
    }

    if ((nowMs - lastDebounceMs_) >= kBtnDebounceMs && rawPressed != stablePressed_) {
        stablePressed_ = rawPressed;
        if (stablePressed_) {
            pressStartMs_ = nowMs;
            longPressFired_ = false;
        } else {
            if (!longPressFired_) {
                if (pendingSingleClick_ && (nowMs - lastReleaseMs_) <= kBtnDoublePressMs) {
                    pendingSingleClick_ = false;
                    return ButtonAction::DoublePress;
                }
                pendingSingleClick_ = true;
                lastReleaseMs_ = nowMs;
            }
        }
    }

    if (stablePressed_ && !longPressFired_ && (nowMs - pressStartMs_) >= kBtnLongPressMs) {
        longPressFired_ = true;
        pendingSingleClick_ = false;
        return ButtonAction::LongPress;
    }

    if (!stablePressed_ && pendingSingleClick_ && (nowMs - lastReleaseMs_) > kBtnDoublePressMs) {
        pendingSingleClick_ = false;
        return ButtonAction::ShortPress;
    }

    return ButtonAction::None;
}

SimulatorOverride& SensorHub::simulator() {
    return simulator_;
}

bool SensorHub::probeImu() {
    if (initMpu6050(kMpuAddrPrimary)) {
        imuAddr_ = kMpuAddrPrimary;
        imuFailCount_ = 0;
        return true;
    }
    if (initMpu6050(kMpuAddrSecondary)) {
        imuAddr_ = kMpuAddrSecondary;
        imuFailCount_ = 0;
        return true;
    }
    imuAddr_ = 0;
    return false;
}

bool SensorHub::initMpu6050(uint8_t addr) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() != 0) {
        return false;
    }

    // Wake from sleep
    Wire.beginTransmission(addr);
    Wire.write(kMpuRegPwrMgmt1);
    Wire.write(0x00);
    if (Wire.endTransmission() != 0) {
        return false;
    }

    // Set +/-4g range (8192 LSB/g)
    Wire.beginTransmission(addr);
    Wire.write(kMpuRegAccelConfig);
    Wire.write(0x08);
    if (Wire.endTransmission() != 0) {
        return false;
    }

    return true;
}

bool SensorHub::readRawImu(float& xG, float& yG, float& zG) {
    if (imuAddr_ == 0) {
        return false;
    }

    Wire.beginTransmission(imuAddr_);
    Wire.write(kMpuRegAccelXoutH);
    if (Wire.endTransmission(false) != 0) {
        return false;
    }

    if (Wire.requestFrom(imuAddr_, static_cast<uint8_t>(6)) != 6) {
        return false;
    }

    const uint8_t axHi = static_cast<uint8_t>(Wire.read());
    const uint8_t axLo = static_cast<uint8_t>(Wire.read());
    const uint8_t ayHi = static_cast<uint8_t>(Wire.read());
    const uint8_t ayLo = static_cast<uint8_t>(Wire.read());
    const uint8_t azHi = static_cast<uint8_t>(Wire.read());
    const uint8_t azLo = static_cast<uint8_t>(Wire.read());

    const int16_t rawX = static_cast<int16_t>((static_cast<uint16_t>(axHi) << 8) | axLo);
    const int16_t rawY = static_cast<int16_t>((static_cast<uint16_t>(ayHi) << 8) | ayLo);
    const int16_t rawZ = static_cast<int16_t>((static_cast<uint16_t>(azHi) << 8) | azLo);

    xG = static_cast<float>(rawX) / kMpuLsbPerG4g;
    yG = static_cast<float>(rawY) / kMpuLsbPerG4g;
    zG = static_cast<float>(rawZ) / kMpuLsbPerG4g;
    return true;
}

void SensorHub::updateImu(const DottieConfig& cfg) {
    if (!baseSnap_.imuPresent) {
        baseSnap_.lonG = 0.0f;
        baseSnap_.latG = 0.0f;
        return;
    }

    float xG = 0.0f;
    float yG = 0.0f;
    float zG = 0.0f;
    if (readRawImu(xG, yG, zG)) {
        imuFailCount_ = 0;
        const ImuReading reading = imuFilter_.update(xG, yG, zG, cfg.flipLon, cfg.flipLat);
        baseSnap_.lonG = reading.lonG;
        baseSnap_.latG = reading.latG;
    } else {
        if (++imuFailCount_ >= 10) {
            baseSnap_.imuPresent = false;
            baseSnap_.lonG = 0.0f;
            baseSnap_.latG = 0.0f;
        }
    }
}

void SensorHub::updateMic(const DottieConfig& cfg, uint32_t nowMs) {
    if ((nowMs - lastMicMs_) < kMicIntervalMs) {
        return;
    }
    lastMicMs_ = nowMs;

    uint16_t samples[kMicSampleCount];
    uint16_t minVal = 4095;
    uint16_t maxVal = 0;
    uint32_t sum = 0;

    for (size_t i = 0; i < kMicSampleCount; ++i) {
        const uint16_t sample = static_cast<uint16_t>(analogRead(Pins::MIC_ADC));
        samples[i] = sample;
        if (sample < minVal) minVal = sample;
        if (sample > maxVal) maxVal = sample;
        sum += sample;
    }

    const uint32_t avg = sum / static_cast<uint32_t>(kMicSampleCount);
    const uint16_t span = (maxVal > minVal) ? (maxVal - minVal) : 0;

    // Detect valid mid-rail bias or non-rail signal activity with hysteresis; ignore floating/railed pins near 0 or 4095
    const bool validBias = (avg >= 200 && avg <= 3895);
    const bool nonRailActivity = (span >= 40 && avg > 50 && avg < 4045);
    if (validBias || nonRailActivity) {
        micInvalidCount_ = 0;
        if (micValidCount_ < 4) {
            ++micValidCount_;
        }
        if (micValidCount_ >= 4) {
            baseSnap_.micPresent = true;
        }
    } else {
        micValidCount_ = 0;
        if (micInvalidCount_ < 20) {
            ++micInvalidCount_;
        }
        if (micInvalidCount_ >= 20) {
            baseSnap_.micPresent = false;
        }
    }

    const BeatResult beat = beatDetector_.processBlock(samples, kMicSampleCount, cfg.micSensitivity, nowMs);
    if (baseSnap_.micPresent) {
        baseSnap_.micLevel = beat.level;
        baseSnap_.beatDetected = beat.beat;
        baseSnap_.musicActive = beat.musicActive;
    } else {
        baseSnap_.micLevel = 0.0f;
        baseSnap_.beatDetected = false;
        baseSnap_.musicActive = false;
    }
}

void SensorHub::updateGps() {
    size_t count = 0;
    while (Serial2.available() > 0 && count < kMaxGpsBytesPerTick) {
        const char ch = static_cast<char>(Serial2.read());
        gps_.encode(ch);
        ++count;
    }

    baseSnap_.gpsPresent = (gps_.charsProcessed() > 16 || gps_.passedChecksum() > 0);
    baseSnap_.gpsFix = gps_.location.isValid() && gps_.location.age() < 5000;
    baseSnap_.gpsSats = gps_.satellites.isValid() ? static_cast<uint8_t>(gps_.satellites.value()) : 0;
    baseSnap_.speedKmh = (gps_.speed.isValid() && gps_.speed.age() < 5000)
                             ? static_cast<float>(gps_.speed.kmph())
                             : 0.0f;

    if (gps_.location.isValid()) {
        baseSnap_.latDeg = gps_.location.lat();
        baseSnap_.lonDeg = gps_.location.lng();
    }

    if (gps_.date.isValid() && gps_.time.isValid()) {
        baseSnap_.utcYear = gps_.date.year();
        baseSnap_.utcMonth = gps_.date.month();
        baseSnap_.utcDay = gps_.date.day();
        baseSnap_.utcHour = gps_.time.hour();
        baseSnap_.utcMinute = gps_.time.minute();
    }
}
