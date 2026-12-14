#pragma once

#include <WebServer.h>
#include <cstdint>
#include <string>

#include "BuzzerAudio.h"
#include "ConfigModel.h"
#include "ConfigStore.h"
#include "PersonalityEngine.h"
#include "SensorHub.h"

class WebPortal {
public:
    void begin(DottieConfig& cfg, ConfigStore& store, SensorHub& sensors, BuzzerAudio& buzzer);
    void handleClient();
    void setRuntimeState(const PersonalityOutput& p, bool isNight, uint32_t fps);

private:
    void handleRoot();
    void handleGetStatus();
    void handleGetConfig();
    void handlePostConfig();
    void handleCalibrate();
    void handleSimulate();
    void handleOtaFinish();
    void handleOtaUpload();
    void handleOtaCheck();
    void applyStaConnection();

    static const char* moodName(IdleMood mood);
    static const char* stateName(ReactionState state);

    WebServer server_{80};
    DottieConfig* cfg_ = nullptr;
    ConfigStore* store_ = nullptr;
    SensorHub* sensors_ = nullptr;
    BuzzerAudio* buzzer_ = nullptr;

    PersonalityOutput runtimePersonality_{};
    bool runtimeIsNight_ = false;
    uint32_t runtimeFps_ = 0;

    bool otaMagicChecked_ = false;
    bool otaStarted_ = false;
    bool otaSuccess_ = false;
    std::string otaError_;

    bool pendingReboot_ = false;
    uint32_t rebootAtMs_ = 0;
};
