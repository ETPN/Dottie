#pragma once

#ifndef DOTTIE_NATIVE_TEST

#include <AnimatedGIF.h>
#include <FS.h>
#include <SPI.h>
#include <cstdint>

#include "DottieCanvas.h"

class GifPlayer {
public:
    bool begin();
    void closeActive();
    bool renderToSprite(DottieCanvas& spr, const char* primarySlot, uint16_t bgColor, uint32_t nowMs,
                        const char* activePack = "", bool* outFrameDrawn = nullptr);
    bool isActive() const { return activeOpen_; }

    fs::FS* storageFs() const { return activeFs_; }
    bool isSdActive() const { return sdPresent_; }
    const char* storageName() const { return sdPresent_ ? "SD Card" : "LittleFS"; }
    uint64_t totalBytes() const;
    uint64_t usedBytes() const;

private:
    bool openPath(const char* path);

    AnimatedGIF gif_;
    SPIClass sdSpi_{HSPI};
    fs::File file_;
    fs::FS* activeFs_ = nullptr;
    bool littleFsReady_ = false;
    bool sdPresent_ = false;
    bool fsReady_ = false;
    bool activeOpen_ = false;
    char activePath_[64]{};
    uint32_t lastFrameMs_ = 0;
    uint32_t nextDelayMs_ = 60;
};

#endif
