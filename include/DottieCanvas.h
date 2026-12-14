#pragma once

#ifndef DOTTIE_NATIVE_TEST

#include <algorithm>
#include <cmath>
#include <cstdint>

#ifndef DOTTIE_BOARD_S3_185

#include <TFT_eSPI.h>

class DottieCanvas {
public:
    explicit DottieCanvas(TFT_eSprite& spr) : spr_(spr) {}

    int16_t width() const { return spr_.width(); }
    int16_t height() const { return spr_.height(); }

    void fillSprite(uint16_t color) { spr_.fillSprite(color); }
    void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
        spr_.fillRect(x, y, w, h, color);
    }
    void drawPixel(int16_t x, int16_t y, uint16_t color) { spr_.drawPixel(x, y, color); }
    void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color) {
        spr_.drawLine(x0, y0, x1, y1, color);
    }
    void fillTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t color) {
        spr_.fillTriangle(x0, y0, x1, y1, x2, y2, color);
    }
    void fillSmoothCircle(int16_t x, int16_t y, int16_t r, uint16_t fg, uint16_t bg) {
        spr_.fillSmoothCircle(x, y, r, fg, bg);
    }
    void fillSmoothRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t fg, uint16_t bg) {
        spr_.fillSmoothRoundRect(x, y, w, h, r, fg, bg);
    }
    void drawWideLine(float x0, float y0, float x1, float y1, float stroke, uint16_t fg, uint16_t bg) {
        spr_.drawWideLine(x0, y0, x1, y1, stroke, fg, bg);
    }
    void drawSmoothArc(int16_t cx, int16_t cy, int16_t rOut, int16_t rIn,
                       uint32_t startAngle, uint32_t endAngle, uint16_t fg, uint16_t bg, bool roundEnds) {
        spr_.drawSmoothArc(cx, cy, rOut, rIn, startAngle, endAngle, fg, bg, roundEnds);
    }
    void drawCenteredText(const char* text, int16_t cx, int16_t cy,
                          uint8_t fontId, uint8_t size, uint16_t fg, uint16_t bg) {
        spr_.setTextDatum(MC_DATUM);
        spr_.setTextFont(fontId);
        spr_.setTextSize(size);
        spr_.setTextColor(fg, bg);
        spr_.drawString(text, cx, cy);
    }

private:
    TFT_eSprite& spr_;
};

#else

#include <Arduino_GFX_Library.h>

class DottieCanvas {
public:
    DottieCanvas() = default;
    void attach(Arduino_Canvas* gfx) { gfx_ = gfx; }

    int16_t width() const { return gfx_ ? gfx_->width() : 360; }
    int16_t height() const { return gfx_ ? gfx_->height() : 360; }

    void fillSprite(uint16_t color) {
        if (gfx_) gfx_->fillScreen(color);
    }
    void fillRect(int16_t x, int16_t y, int16_t w, int16_t h, uint16_t color) {
        if (gfx_) gfx_->fillRect(x, y, w, h, color);
    }
    void drawPixel(int16_t x, int16_t y, uint16_t color) {
        if (gfx_) gfx_->drawPixel(x, y, color);
    }
    void drawLine(int16_t x0, int16_t y0, int16_t x1, int16_t y1, uint16_t color) {
        if (gfx_) gfx_->drawLine(x0, y0, x1, y1, color);
    }
    void fillTriangle(int16_t x0, int16_t y0, int16_t x1, int16_t y1, int16_t x2, int16_t y2, uint16_t color) {
        if (gfx_) gfx_->fillTriangle(x0, y0, x1, y1, x2, y2, color);
    }
    void fillSmoothCircle(int16_t x, int16_t y, int16_t r, uint16_t fg, uint16_t bg) {
        (void)bg;
        if (gfx_ && r > 0) gfx_->fillCircle(x, y, r, fg);
    }
    void fillSmoothRoundRect(int16_t x, int16_t y, int16_t w, int16_t h, int16_t r, uint16_t fg, uint16_t bg) {
        (void)bg;
        if (gfx_ && w > 0 && h > 0) gfx_->fillRoundRect(x, y, w, h, std::max<int16_t>(0, r), fg);
    }
    void drawWideLine(float x0, float y0, float x1, float y1, float stroke, uint16_t fg, uint16_t bg) {
        (void)bg;
        if (!gfx_) return;
        const float r = std::max(0.5f, stroke * 0.5f);
        const int16_t capR = static_cast<int16_t>(std::lround(r));
        const float dx = x1 - x0;
        const float dy = y1 - y0;
        const float len = std::sqrt(dx * dx + dy * dy);
        if (len < 0.5f) {
            gfx_->fillCircle(static_cast<int16_t>(std::lround(x0)), static_cast<int16_t>(std::lround(y0)),
                             std::max<int16_t>(1, capR), fg);
            return;
        }
        const float nx = (-dy / len) * r;
        const float ny = (dx / len) * r;
        const int16_t ax = static_cast<int16_t>(std::lround(x0 + nx));
        const int16_t ay = static_cast<int16_t>(std::lround(y0 + ny));
        const int16_t bx = static_cast<int16_t>(std::lround(x0 - nx));
        const int16_t by = static_cast<int16_t>(std::lround(y0 - ny));
        const int16_t cx = static_cast<int16_t>(std::lround(x1 + nx));
        const int16_t cy = static_cast<int16_t>(std::lround(y1 + ny));
        const int16_t dx2 = static_cast<int16_t>(std::lround(x1 - nx));
        const int16_t dy2 = static_cast<int16_t>(std::lround(y1 - ny));
        gfx_->fillTriangle(ax, ay, bx, by, cx, cy, fg);
        gfx_->fillTriangle(bx, by, dx2, dy2, cx, cy, fg);
        if (capR >= 1) {
            gfx_->fillCircle(static_cast<int16_t>(std::lround(x0)), static_cast<int16_t>(std::lround(y0)), capR, fg);
            gfx_->fillCircle(static_cast<int16_t>(std::lround(x1)), static_cast<int16_t>(std::lround(y1)), capR, fg);
        }
    }
    void drawSmoothArc(int16_t cx, int16_t cy, int16_t rOut, int16_t rIn,
                       uint32_t startAngle, uint32_t endAngle, uint16_t fg, uint16_t bg, bool roundEnds) {
        (void)bg;
        if (!gfx_ || rOut <= rIn) return;
        const uint32_t s = (startAngle + 90u) % 360u;
        const uint32_t e = (endAngle + 90u) % 360u;
        if (startAngle == 0u && endAngle == 360u) {
            gfx_->fillArc(cx, cy, rOut, rIn, 0.0f, 360.0f, fg);
            return;
        }
        if (s < e) {
            gfx_->fillArc(cx, cy, rOut, rIn, static_cast<float>(s), static_cast<float>(e), fg);
        } else if (s > e) {
            gfx_->fillArc(cx, cy, rOut, rIn, static_cast<float>(s), 360.0f, fg);
            if (e > 0u) {
                gfx_->fillArc(cx, cy, rOut, rIn, 0.0f, static_cast<float>(e), fg);
            }
        }
        if (roundEnds) {
            constexpr float kDegToRad = 0.017453292519943295f;
            const float midR = static_cast<float>(rIn + rOut) * 0.5f;
            const int16_t capR = std::max<int16_t>(1, (rOut - rIn) / 2);
            const float radS = static_cast<float>(startAngle) * kDegToRad;
            const float radE = static_cast<float>(endAngle) * kDegToRad;
            gfx_->fillCircle(cx - static_cast<int16_t>(std::lround(std::sin(radS) * midR)),
                             cy + static_cast<int16_t>(std::lround(std::cos(radS) * midR)), capR, fg);
            gfx_->fillCircle(cx - static_cast<int16_t>(std::lround(std::sin(radE) * midR)),
                             cy + static_cast<int16_t>(std::lround(std::cos(radE) * midR)), capR, fg);
        }
    }
    void drawCenteredText(const char* text, int16_t cx, int16_t cy,
                          uint8_t fontId, uint8_t size, uint16_t fg, uint16_t bg) {
        (void)bg;
        if (!gfx_ || text == nullptr) return;
        const uint8_t baseMul = (fontId >= 6) ? 3 : ((fontId >= 4) ? 2 : 1);
        const uint8_t ts = std::max<uint8_t>(1, static_cast<uint8_t>(baseMul * std::max<uint8_t>(1, size)));
        gfx_->setTextSize(ts);
        gfx_->setTextColor(fg);
        int16_t x1 = 0, y1 = 0;
        uint16_t w = 0, h = 0;
        gfx_->getTextBounds(text, 0, 0, &x1, &y1, &w, &h);
        gfx_->setCursor(cx - x1 - static_cast<int16_t>(w) / 2, cy - y1 - static_cast<int16_t>(h) / 2);
        gfx_->print(text);
    }

private:
    Arduino_Canvas* gfx_ = nullptr;
};

#endif

#endif
