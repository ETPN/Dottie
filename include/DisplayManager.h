#pragma once

#include <cstdint>
#include <TFT_eSPI.h>

class DisplayManager {
public:
    bool begin(uint8_t rotation, uint8_t brightness);
    TFT_eSprite& canvas();
    void pushFrame();
    void setBrightness(uint8_t level);
    void setRotation(uint8_t rotation);

private:
    static constexpr uint8_t kBacklightChannel = 0;
    static constexpr uint32_t kBacklightFreqHz = 5000;
    static constexpr uint8_t kBacklightResolutionBits = 8;

    TFT_eSPI tft_{};
    TFT_eSprite sprite_{&tft_};
    bool spriteCreated_ = false;
    bool backlightReady_ = false;
};
