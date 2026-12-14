#pragma once

#ifndef DOTTIE_NATIVE_TEST

#include <AnimatedGIF.h>
#include <FS.h>
#include <TFT_eSPI.h>
#include <cstdint>

class GifPlayer {
public:
    bool begin();
    void closeActive();
    bool renderToSprite(TFT_eSprite& spr, const char* primarySlot, uint16_t bgColor, uint32_t nowMs);
    bool isActive() const { return activeOpen_; }

private:
    bool openPath(const char* path);

    AnimatedGIF gif_;
    fs::File file_;
    bool fsReady_ = false;
    bool activeOpen_ = false;
    char activePath_[32]{};
    uint32_t lastFrameMs_ = 0;
    uint32_t nextDelayMs_ = 60;
};

#endif
