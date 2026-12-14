#pragma once

#include <cstdint>

#include "ConfigModel.h"
#include "DottieCanvas.h"
#include "PersonalityEngine.h"
#include "SensorSnapshot.h"

class GifPlayer;

class Renderer {
public:
    void drawBootSplash(DottieCanvas& spr, float progress, const DottieConfig& cfg);
    void renderFrame(DottieCanvas& spr, const PersonalityOutput& p, const SensorSnapshot& snap,
                     const DottieConfig& cfg, bool isNight, uint32_t nowMs,
                     GifPlayer* gifPlayer = nullptr);
};
