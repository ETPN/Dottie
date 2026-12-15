#pragma once

#include <FS.h>
#include <WebServer.h>
#include <cstdint>
#include <string>

#include "BuzzerAudio.h"
#include "ConfigModel.h"
#include "ConfigStore.h"
#include "GifPlayer.h"
#include "PersonalityEngine.h"
#include "SensorHub.h"

class WebPortal {
public:
    void begin(DottieConfig& cfg, ConfigStore& store, SensorHub& sensors, BuzzerAudio& buzzer,
               GifPlayer& gifPlayer);
    void handleClient();
    void setRuntimeState(const PersonalityOutput& p, bool isNight, uint32_t fps, bool screenOff = false);
    bool consumeActivity();
    bool consumeSimReset();

private:
    void handleRoot();
    void handleGetStatus();
    void handleGetConfig();
    void handlePostConfig();
    void handleCalibrate();
    void handleSimulate();
    void handleChimeLearn();
    void handleOtaFinish();
    void handleOtaUpload();
    void handleOtaCheck();
    void handleOtaRemoteInstall();
    void handleGetGifs();
    void handleGifUploadFinish();
    void handleGifUpload();
    void handleGifDelete();
    void handlePacksList();
    void handlePacksPreview();
    void handlePacksInstall();
    void handlePacksSelect();
    void handlePacksDelete();
    void applyStaConnection();
    void restartMdns();
    void sendJson(int code, const String& body);
    void sendJson(int code, const char* body);

    static const char* moodName(IdleMood mood);
    static const char* stateName(ReactionState state);

    WebServer server_{80};
    DottieConfig* cfg_ = nullptr;
    ConfigStore* store_ = nullptr;
    SensorHub* sensors_ = nullptr;
    BuzzerAudio* buzzer_ = nullptr;
    GifPlayer* gifPlayer_ = nullptr;

    PersonalityOutput runtimePersonality_{};
    bool runtimeIsNight_ = false;
    uint32_t runtimeFps_ = 0;
    bool runtimeScreenOff_ = false;
    bool activityFlag_ = false;
    bool simResetFlag_ = false;
    volatile bool mdnsReinitPending_ = false;
    uint32_t lastStaIpRaw_ = 0u;

    bool otaMagicChecked_ = false;
    bool otaStarted_ = false;
    bool otaSuccess_ = false;
    std::string otaError_;
    std::string remoteOtaUrl_;
    std::string remoteOtaVersion_;

    bool pendingReboot_ = false;
    uint32_t rebootAtMs_ = 0;

    fs::File gifUploadFile_;
    char gifUploadSlot_[16]{};
    bool gifUploadValid_ = false;
    bool gifUploadSuccess_ = false;
    std::string gifUploadError_;
};
