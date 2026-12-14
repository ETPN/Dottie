#pragma once

#include <cstdint>
#include <TFT_eSPI.h>

#include "ConfigModel.h"
#include "PersonalityEngine.h"
#include "SensorSnapshot.h"

class GifPlayer;

class Renderer {
public:
    void drawBootSplash(TFT_eSprite& spr, float progress, ThemeId theme);
    void renderFrame(TFT_eSprite& spr, const PersonalityOutput& p, const SensorSnapshot& snap,
                     const DottieConfig& cfg, bool isNight, uint32_t nowMs,
                     GifPlayer* gifPlayer = nullptr);
};
