#include "DisplayManager.h"

#include <Arduino.h>

#ifndef DOTTIE_BOARD_S3_185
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

DottieCanvas& DisplayManager::canvas() {
    return canvas_;
}

void DisplayManager::pushFrame() {
    if (spriteCreated_) {
        sprite_.pushSprite(0, 0);
    }
}

void DisplayManager::pushRegion(int16_t x, int16_t y, int16_t w, int16_t h) {
    if (spriteCreated_) {
        sprite_.pushSprite(x, y, x, y, w, h);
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

void DisplayManager::setScreenOff(bool off, uint8_t restoreBrightness) {
    if (off) {
        setBrightness(0);
        if (spriteCreated_) {
            sprite_.fillSprite(TFT_BLACK);
            sprite_.pushSprite(0, 0);
        }
    } else {
        setBrightness(restoreBrightness);
    }
}

#else

#include "BoardS3_185.h"
#include "Pins.h"

bool DisplayManager::begin(uint8_t rotation, uint8_t brightness) {
    BoardS3::initExpanderAndResetLcd();

    ledcSetup(kBacklightChannel, kBacklightFreqHz, kBacklightResolutionBits);
    ledcAttachPin(Pins::TFT_BLK, kBacklightChannel);
    backlightReady_ = true;
    setBrightness(0);

    bus_ = new Arduino_ESP32QSPI(
        Pins::LCD_CS,
        Pins::LCD_SCK,
        Pins::LCD_D0,
        Pins::LCD_D1,
        Pins::LCD_D2,
        Pins::LCD_D3,
        false);
    panel_ = new Arduino_ST77916(bus_, -1, 0, true, 360, 360);
    fb_ = new Arduino_Canvas(360, 360, panel_);

    if (!fb_->begin(60000000)) {
        delete fb_;
        fb_ = nullptr;
        delete panel_;
        panel_ = nullptr;
        delete bus_;
        bus_ = nullptr;
        spriteCreated_ = false;
        return false;
    }

    panel_->setRotation(static_cast<uint8_t>(rotation & 0x03u));
    fb_->setRotation(0);
    canvas_.attach(fb_);
    spriteCreated_ = true;
    fb_->fillScreen(BLACK);
    fb_->flush();
    setBrightness(brightness);
    return true;
}

DottieCanvas& DisplayManager::canvas() {
    return canvas_;
}

void DisplayManager::pushFrame() {
    if (spriteCreated_ && fb_ != nullptr) {
        fb_->flush();
    }
}

void DisplayManager::pushRegion(int16_t x, int16_t y, int16_t w, int16_t h) {
    (void)x;
    (void)y;
    (void)w;
    (void)h;
    pushFrame();
}

void DisplayManager::setBrightness(uint8_t level) {
    if (backlightReady_) {
        ledcWrite(kBacklightChannel, level);
    }
}

void DisplayManager::setRotation(uint8_t rotation) {
    if (panel_ != nullptr) {
        panel_->setRotation(static_cast<uint8_t>(rotation & 0x03u));
    }
    if (fb_ != nullptr) {
        fb_->setRotation(0);
    }
}

void DisplayManager::setScreenOff(bool off, uint8_t restoreBrightness) {
    if (off) {
        setBrightness(0);
        if (spriteCreated_ && fb_ != nullptr) {
            fb_->fillScreen(BLACK);
            fb_->flush();
        }
    } else {
        setBrightness(restoreBrightness);
    }
}

#endif
