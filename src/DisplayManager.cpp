#include "DisplayManager.h"

#include <Arduino.h>
// platformio.ini defines TFT_* pin macros for TFT_eSPI; undefine them before Pins.h
#undef TFT_SCLK
#undef TFT_MOSI
#undef TFT_CS
#undef TFT_DC
#undef TFT_RST
#include "Pins.h"

bool DisplayManager::begin(uint8_t rotation, uint8_t brightness) {
    tft_.init();
    setRotation(rotation);
    tft_.fillScreen(TFT_BLACK);

    ledcSetup(kBacklightChannel, kBacklightFreqHz, kBacklightResolutionBits);
    ledcAttachPin(Pins::TFT_BLK, kBacklightChannel);
    backlightReady_ = true;
    setBrightness(brightness);

    sprite_.setColorDepth(8);
    void* buf = sprite_.createSprite(tft_.width(), tft_.height());
    spriteCreated_ = (buf != nullptr);
    if (!spriteCreated_) {
        return false;
    }

    sprite_.fillSprite(TFT_BLACK);
    return true;
}

TFT_eSprite& DisplayManager::canvas() {
    return sprite_;
}

void DisplayManager::pushFrame() {
    if (spriteCreated_) {
        sprite_.pushSprite(0, 0);
    }
}

void DisplayManager::setBrightness(uint8_t level) {
    if (backlightReady_) {
        ledcWrite(kBacklightChannel, level);
    }
}

void DisplayManager::setRotation(uint8_t rotation) {
    const uint8_t clamped = static_cast<uint8_t>(rotation & 0x03u);
    tft_.setRotation(clamped);
}
