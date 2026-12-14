#ifndef DOTTIE_NATIVE_TEST

#include "GifPlayer.h"

#include <LittleFS.h>
#ifndef DOTTIE_BOARD_S3_185
#include <SD.h>
#else
#include <SD_MMC.h>
#endif
#include <algorithm>
#include <cstring>

#ifdef TFT_SCLK
#undef TFT_SCLK
#endif
#ifdef TFT_MOSI
#undef TFT_MOSI
#endif
#ifdef TFT_CS
#undef TFT_CS
#endif
#ifdef TFT_DC
#undef TFT_DC
#endif
#ifdef TFT_RST
#undef TFT_RST
#endif

#include "GifSlot.h"
#include "Pins.h"

namespace {

struct GifDrawContext {
    DottieCanvas* spr;
    uint16_t bgColor;
    int16_t canvasH;
};

fs::File* gActiveFile = nullptr;
fs::FS* gActiveFs = nullptr;
GifDrawContext gDrawCtx{nullptr, 0, 240};

void* gifOpenFile(const char* filename, int32_t* pFileSize) {
    if (gActiveFile == nullptr || gActiveFs == nullptr) {
        return nullptr;
    }
    *gActiveFile = gActiveFs->open(filename, "r");
    if (!*gActiveFile) {
        return nullptr;
    }
    *pFileSize = static_cast<int32_t>(gActiveFile->size());
    return static_cast<void*>(gActiveFile);
}

void gifCloseFile(void* pHandle) {
    fs::File* f = static_cast<fs::File*>(pHandle);
    if (f != nullptr && *f) {
        f->close();
    }
}

int32_t gifReadFile(GIFFILE* pFile, uint8_t* pBuf, int32_t iLen) {
    fs::File* f = static_cast<fs::File*>(pFile->fHandle);
    if (f == nullptr || !*f) {
        return 0;
    }
    int32_t bytesToRead = iLen;
    if ((pFile->iSize - pFile->iPos) < bytesToRead) {
        bytesToRead = pFile->iSize - pFile->iPos;
    }
    if (bytesToRead <= 0) {
        return 0;
    }
    const int32_t bytesRead = static_cast<int32_t>(f->read(pBuf, static_cast<size_t>(bytesToRead)));
    pFile->iPos = static_cast<int32_t>(f->position());
    return bytesRead;
}

int32_t gifSeekFile(GIFFILE* pFile, int32_t iPosition) {
    fs::File* f = static_cast<fs::File*>(pFile->fHandle);
    if (f == nullptr || !*f) {
        return 0;
    }
    f->seek(static_cast<uint32_t>(iPosition));
    pFile->iPos = static_cast<int32_t>(f->position());
    return pFile->iPos;
}

void gifDrawCallback(GIFDRAW* pDraw) {
    DottieCanvas* spr = gDrawCtx.spr;
    if (spr == nullptr || pDraw == nullptr || pDraw->pPixels == nullptr || pDraw->pPalette == nullptr) {
        return;
    }

    const int16_t sprW = spr->width();
    const int16_t sprH = spr->height();
    const int16_t canvasH = std::max<int16_t>(1, gDrawCtx.canvasH);
    const int16_t scaleX = std::max<int16_t>(1, sprW / std::max<int>(1, pDraw->iCanvasWidth));
    const int16_t scaleY = std::max<int16_t>(1, sprH / canvasH);
    const int16_t scale = std::min<int16_t>(scaleX, scaleY);

    const int16_t originX = (sprW - pDraw->iCanvasWidth * scale) / 2;
    const int16_t originY = (sprH - canvasH * scale) / 2;
    const int16_t dy = originY + (pDraw->iY + pDraw->y) * scale;

    if (dy + scale <= 0 || dy >= sprH) {
        return;
    }

    const bool hasTrans = (pDraw->ucHasTransparency != 0);
    const uint8_t transIdx = pDraw->ucTransparent;
    const bool restoreBg = (pDraw->ucDisposalMethod == 2);

    for (int i = 0; i < pDraw->iWidth; ++i) {
        const int16_t dx = originX + (pDraw->iX + i) * scale;
        if (dx + scale <= 0 || dx >= sprW) {
            continue;
        }
        const uint8_t idx = pDraw->pPixels[i];
        if (hasTrans && idx == transIdx) {
            if (!restoreBg) {
                continue;
            }
            if (scale == 1) {
                spr->drawPixel(dx, dy, gDrawCtx.bgColor);
            } else {
                spr->fillRect(dx, dy, scale, scale, gDrawCtx.bgColor);
            }
        } else {
            const uint16_t color = pDraw->pPalette[idx];
            if (scale == 1) {
                spr->drawPixel(dx, dy, color);
            } else {
                spr->fillRect(dx, dy, scale, scale, color);
            }
        }
    }
}

}  // namespace

bool GifPlayer::begin() {
    littleFsReady_ = LittleFS.begin(true);
    if (littleFsReady_ && !LittleFS.exists("/gifs")) {
        LittleFS.mkdir("/gifs");
    }

#ifndef DOTTIE_BOARD_S3_185
    sdSpi_.begin(Pins::SD_SCK, Pins::SD_MISO, Pins::SD_MOSI, Pins::SD_CS);
    if (SD.begin(Pins::SD_CS, sdSpi_, 16000000) && SD.cardType() != CARD_NONE) {
        if (!SD.exists("/gifs")) {
            SD.mkdir("/gifs");
        }
        sdPresent_ = true;
        activeFs_ = &SD;
    } else {
        SD.end();
        sdPresent_ = false;
        activeFs_ = littleFsReady_ ? static_cast<fs::FS*>(&LittleFS) : nullptr;
    }
#else
    SD_MMC.setPins(Pins::SD_MMC_CLK, Pins::SD_MMC_CMD, Pins::SD_MMC_D0);
    if (SD_MMC.begin("/sdcard", true) && SD_MMC.cardType() != CARD_NONE) {
        if (!SD_MMC.exists("/gifs")) {
            SD_MMC.mkdir("/gifs");
        }
        sdPresent_ = true;
        activeFs_ = &SD_MMC;
    } else {
        SD_MMC.end();
        sdPresent_ = false;
        activeFs_ = littleFsReady_ ? static_cast<fs::FS*>(&LittleFS) : nullptr;
    }
#endif

    gif_.begin(LITTLE_ENDIAN_PIXELS);
    gActiveFile = &file_;
    gActiveFs = activeFs_;
    fsReady_ = (activeFs_ != nullptr);
    return fsReady_;
}

uint64_t GifPlayer::totalBytes() const {
    if (sdPresent_) {
#ifndef DOTTIE_BOARD_S3_185
        return SD.totalBytes();
#else
        return SD_MMC.totalBytes();
#endif
    }
    return littleFsReady_ ? static_cast<uint64_t>(LittleFS.totalBytes()) : 0ull;
}

uint64_t GifPlayer::usedBytes() const {
    if (sdPresent_) {
#ifndef DOTTIE_BOARD_S3_185
        return SD.usedBytes();
#else
        return SD_MMC.usedBytes();
#endif
    }
    return littleFsReady_ ? static_cast<uint64_t>(LittleFS.usedBytes()) : 0ull;
}

void GifPlayer::closeActive() {
    if (activeOpen_) {
        gif_.close();
        activeOpen_ = false;
    }
    if (file_) {
        file_.close();
    }
    activePath_[0] = '\0';
}

bool GifPlayer::openPath(const char* path) {
    closeActive();
    gActiveFile = &file_;
    gActiveFs = activeFs_;
    if (gActiveFs == nullptr || !gif_.open(path, gifOpenFile, gifCloseFile, gifReadFile, gifSeekFile, gifDrawCallback)) {
        return false;
    }
    std::strncpy(activePath_, path, sizeof(activePath_) - 1);
    activePath_[sizeof(activePath_) - 1] = '\0';
    activeOpen_ = true;
    return true;
}

bool GifPlayer::renderToSprite(DottieCanvas& spr, const char* primarySlot, uint16_t bgColor, uint32_t nowMs,
                               const char* activePack, bool* outFrameDrawn) {
    if (outFrameDrawn != nullptr) {
        *outFrameDrawn = false;
    }
    if (!fsReady_ || activeFs_ == nullptr) {
        return false;
    }

    char targetPath[64]{};
    char candidate[64];
    const bool hasPack = (activePack != nullptr && GifSlot::isValidPackId(activePack));

    if (hasPack) {
        GifSlot::formatPackGifPath(activePack, primarySlot, candidate, sizeof(candidate));
        if (candidate[0] != '\0' && activeFs_->exists(candidate)) {
            std::strncpy(targetPath, candidate, sizeof(targetPath) - 1);
        } else {
            GifSlot::formatPackGifPath(activePack, "idle", candidate, sizeof(candidate));
            if (candidate[0] != '\0' && activeFs_->exists(candidate)) {
                std::strncpy(targetPath, candidate, sizeof(targetPath) - 1);
            }
        }
    }

    if (targetPath[0] == '\0') {
        GifSlot::formatGifPath(primarySlot, candidate, sizeof(candidate));
        if (candidate[0] != '\0' && activeFs_->exists(candidate)) {
            std::strncpy(targetPath, candidate, sizeof(targetPath) - 1);
        } else if (sdPresent_ && GifSlot::isValidSlotName(primarySlot)) {
            std::snprintf(candidate, sizeof(candidate), "/%s.gif", primarySlot);
            if (activeFs_->exists(candidate)) {
                std::strncpy(targetPath, candidate, sizeof(targetPath) - 1);
            }
        }
    }

    if (targetPath[0] == '\0') {
        GifSlot::formatGifPath("idle", candidate, sizeof(candidate));
        if (candidate[0] != '\0' && activeFs_->exists(candidate)) {
            std::strncpy(targetPath, candidate, sizeof(targetPath) - 1);
        } else if (sdPresent_ && activeFs_->exists("/idle.gif")) {
            std::strncpy(targetPath, "/idle.gif", sizeof(targetPath) - 1);
        } else {
            closeActive();
            return false;
        }
    }

    const bool switching = !activeOpen_ || (std::strcmp(activePath_, targetPath) != 0);
    if (switching) {
        spr.fillSprite(bgColor);
        if (!openPath(targetPath)) {
            return false;
        }
    } else if (static_cast<uint32_t>(nowMs - lastFrameMs_) < nextDelayMs_) {
        return true;
    }

    gDrawCtx.spr = &spr;
    gDrawCtx.bgColor = bgColor;
    gDrawCtx.canvasH = static_cast<int16_t>(gif_.getCanvasHeight());

    int delayMs = 60;
    int rc = gif_.playFrame(false, &delayMs);
    if (rc == 0) {
        gif_.reset();
        rc = gif_.playFrame(false, &delayMs);
    }
    gDrawCtx.spr = nullptr;

    if (rc < 0) {
        closeActive();
        return false;
    }

    if (delayMs < 20) {
        delayMs = 20;
    } else if (delayMs > 2000) {
        delayMs = 2000;
    }
    lastFrameMs_ = nowMs;
    nextDelayMs_ = static_cast<uint32_t>(delayMs);
    if (outFrameDrawn != nullptr) {
        *outFrameDrawn = true;
    }
    return true;
}

#endif
