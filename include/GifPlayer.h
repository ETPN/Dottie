#pragma once

#ifndef DOTTIE_NATIVE_TEST

#include <AnimatedGIF.h>
#include <FS.h>
#ifndef DOTTIE_BOARD_S3_185
#include <SPI.h>
#endif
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
#ifndef DOTTIE_BOARD_S3_185
    SPIClass sdSpi_{HSPI};
#endif
    fs::File file_;
    fs::FS* activeFs_ = nullptr;
    bool littleFsReady_ = false;
    bool sdPresent_ = false;
    bool fsReady_ = false;
    bool activeOpen_ = false;
    bool loopPending_ = false;
    bool prevDispose2_ = false;
    int16_t prevDispX_ = 0;
    int16_t prevDispY_ = 0;
    int16_t prevDispW_ = 0;
    int16_t prevDispH_ = 0;
    char activePath_[64]{};
    char cachedPack_[28]{};
    char cachedSlot_[16]{};
    char cachedPath_[64]{};
    bool cachedValid_ = false;
    bool cachedMissing_ = false;
    uint32_t lastFrameMs_ = 0;
    uint32_t nextDelayMs_ = 60;
};

#endif
