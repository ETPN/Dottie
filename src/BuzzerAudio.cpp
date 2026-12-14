#include "BuzzerAudio.h"

#include <Arduino.h>
// platformio.ini defines TFT_* pin macros for TFT_eSPI; undefine them before Pins.h
#undef TFT_SCLK
#undef TFT_MOSI
#undef TFT_CS
#undef TFT_DC
#undef TFT_RST
#include "Pins.h"

void BuzzerAudio::begin() {
    ledcSetup(kBuzzerChannel, kDefaultFreqHz, kResolutionBits);
    ledcAttachPin(Pins::BUZZER_PWM, kBuzzerChannel);
    ledcWriteTone(kBuzzerChannel, 0);
    ready_ = true;
    lastFreqHz_ = 0;
}

void BuzzerAudio::play(SoundEvent ev) {
    sequencer_.enqueue(ev);
}

void BuzzerAudio::update(uint32_t nowMs, bool enabled) {
    const uint16_t freq = sequencer_.tick(nowMs, !enabled);
    if (!ready_) {
        return;
    }
    if (freq != lastFreqHz_) {
        ledcWriteTone(kBuzzerChannel, freq);
        lastFreqHz_ = freq;
    }
}
