#include "WebPortal.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <LittleFS.h>
#include <Update.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <cstring>

#ifdef DOTTIE_BOARD_S3_185
#include "BoardS3_185.h"
#endif
#include "AppVersion.h"
#include "GifSlot.h"
#include "OtaManifest.h"
#include "WebUiHtml.h"

namespace {

void copyJsonString(JsonVariantConst src, char* dst, size_t dstSize) {
    if (dstSize == 0 || src.isNull()) {
        return;
    }
    const char* s = src.as<const char*>();
    if (s == nullptr) {
        return;
    }
    std::strncpy(dst, s, dstSize - 1);
    dst[dstSize - 1] = '\0';
}

bool openHttpsGet(WiFiClientSecure& tlsClient, HTTPClient& http, const char* url, uint16_t timeoutMs) {
    if (!OtaManifest::isSafeHttpUrl(url)) {
        return false;
    }
    http.setTimeout(timeoutMs);
    http.setFollowRedirects(HTTPC_STRICT_FOLLOW_REDIRECTS);
    if (std::strncmp(url, "https://", 8) == 0) {
        tlsClient.setInsecure();
        return http.begin(tlsClient, url);
    }
    return http.begin(url);
}

bool hasTlsHeap() {
    return ESP.getMaxAllocHeap() >= 36000u;
}

bool isPackInstalled(fs::FS* fs, const char* packId) {
    if (fs == nullptr || !GifSlot::isValidPackId(packId)) {
        return false;
    }
    char dirPath[40];
    std::snprintf(dirPath, sizeof(dirPath), "/gifs/%s", packId);
    return fs->exists(dirPath);
}

}  // namespace

void WebPortal::begin(DottieConfig& cfg, ConfigStore& store, SensorHub& sensors, BuzzerAudio& buzzer,
                      GifPlayer& gifPlayer) {
    cfg_ = &cfg;
    store_ = &store;
    sensors_ = &sensors;
    buzzer_ = &buzzer;
    gifPlayer_ = &gifPlayer;

    const bool hasSta = (cfg_->staSsid[0] != '\0');
    WiFi.mode(hasSta ? WIFI_AP_STA : WIFI_AP);
    WiFi.softAPConfig(IPAddress(192, 168, 4, 1), IPAddress(192, 168, 4, 1), IPAddress(255, 255, 255, 0));
    const char* apPass = (cfg_->apPass[0] != '\0') ? cfg_->apPass : nullptr;
    WiFi.softAP(cfg_->apSsid, apPass);

    if (hasSta) {
        WiFi.begin(cfg_->staSsid, cfg_->staPass);
    }

    if (MDNS.begin("dottie")) {
        MDNS.addService("http", "tcp", 80);
    }

    server_.on("/", HTTP_GET, [this]() { handleRoot(); });
    server_.on("/api/status", HTTP_GET, [this]() { handleGetStatus(); });
    server_.on("/api/config", HTTP_GET, [this]() { handleGetConfig(); });
    server_.on("/api/config", HTTP_POST, [this]() { handlePostConfig(); });
    server_.on("/api/calibrate", HTTP_POST, [this]() { handleCalibrate(); });
    server_.on("/api/simulate", HTTP_POST, [this]() { handleSimulate(); });
    server_.on("/api/chime/learn", HTTP_POST, [this]() { handleChimeLearn(); });
    server_.on("/api/ota", HTTP_POST, [this]() { handleOtaFinish(); }, [this]() { handleOtaUpload(); });
    server_.on("/api/ota/check", HTTP_POST, [this]() { handleOtaCheck(); });
    server_.on("/api/ota/install", HTTP_POST, [this]() { handleOtaRemoteInstall(); });
    server_.on("/api/gifs", HTTP_GET, [this]() { handleGetGifs(); });
    server_.on("/api/gifs/upload", HTTP_POST, [this]() { handleGifUploadFinish(); }, [this]() { handleGifUpload(); });
    server_.on("/api/gifs/delete", HTTP_POST, [this]() { handleGifDelete(); });
    server_.on("/api/packs/list", HTTP_POST, [this]() { handlePacksList(); });
    server_.on("/api/packs/preview", HTTP_GET, [this]() { handlePacksPreview(); });
    server_.on("/api/packs/install", HTTP_POST, [this]() { handlePacksInstall(); });
    server_.on("/api/packs/select", HTTP_POST, [this]() { handlePacksSelect(); });
    server_.on("/api/packs/delete", HTTP_POST, [this]() { handlePacksDelete(); });

    server_.begin();
}

void WebPortal::handleClient() {
    server_.handleClient();

    if (pendingReboot_ && static_cast<int32_t>(millis() - rebootAtMs_) >= 0) {
        pendingReboot_ = false;
        ESP.restart();
    }
}

void WebPortal::setRuntimeState(const PersonalityOutput& p, bool isNight, uint32_t fps, bool screenOff) {
    runtimePersonality_ = p;
    runtimeIsNight_ = isNight;
    runtimeFps_ = fps;
    runtimeScreenOff_ = screenOff;
}

bool WebPortal::consumeActivity() {
    const bool had = activityFlag_;
    activityFlag_ = false;
    return had;
}

void WebPortal::handleRoot() {
    activityFlag_ = true;
    server_.send_P(200, "text/html", kWebUiHtml);
}

void WebPortal::handleGetStatus() {
    JsonDocument doc;
    const SensorSnapshot& snap = sensors_->snapshot();

    doc["state"] = static_cast<uint8_t>(runtimePersonality_.state);
    doc["stateName"] = stateName(runtimePersonality_.state);
    doc["mood"] = static_cast<uint8_t>(runtimePersonality_.mood);
    doc["moodName"] = moodName(runtimePersonality_.mood);
    doc["mode"] = static_cast<uint8_t>(cfg_->mode);
    doc["faceStyle"] = static_cast<uint8_t>(cfg_->faceStyle);
    doc["danceStyle"] = static_cast<uint8_t>(cfg_->danceStyle);
    doc["danceVariant"] = runtimePersonality_.danceVariant;
    doc["gifPack"] = cfg_->gifPack;
    doc["fwVersion"] = AppVersion::kFirmwareVersion;
    doc["boardTarget"] = AppVersion::kBoardTarget;
    doc["isNight"] = runtimeIsNight_;
    doc["screenOff"] = runtimeScreenOff_;
    doc["dimMode"] = static_cast<uint8_t>(cfg_->dimMode);
    doc["manualNight"] = cfg_->manualNight;
    doc["fps"] = runtimeFps_;

    doc["lonG"] = snap.lonG;
    doc["latG"] = snap.latG;
    doc["speedKmh"] = snap.speedKmh;
    doc["micLevel"] = snap.micLevel;
    doc["beatDetected"] = snap.beatDetected;
    doc["musicActive"] = snap.musicActive;
    doc["chimeActive"] = snap.chimeActive;
    doc["chimeFreqHz"] = snap.chimeFreqHz;
    doc["chimeLearning"] = (sensors_ != nullptr) && sensors_->isChimeLearning();

    doc["imuPresent"] = snap.imuPresent;
    doc["gpsPresent"] = snap.gpsPresent;
    doc["micPresent"] = snap.micPresent;
    doc["sdPresent"] = (gifPlayer_ != nullptr) && gifPlayer_->isSdActive();
    doc["gifStorage"] = (gifPlayer_ != nullptr) ? gifPlayer_->storageName() : "LittleFS";
#ifdef DOTTIE_BOARD_S3_185
    doc["board"] = BoardS3::boardTag();
#else
    doc["board"] = "ESP32-1.28";
#endif
    doc["simActive"] = snap.simActive;
    doc["gpsFix"] = snap.gpsFix;
    doc["gpsSats"] = snap.gpsSats;

    const bool staConnected = (WiFi.status() == WL_CONNECTED);
    doc["staConnected"] = staConnected;
    doc["staIp"] = staConnected ? WiFi.localIP().toString() : "";
    doc["apIp"] = WiFi.softAPIP().toString();
    doc["freeHeap"] = ESP.getFreeHeap();

    String out;
    serializeJson(doc, out);
    server_.send(200, "application/json", out);
}

void WebPortal::handleGetConfig() {
    JsonDocument doc;
    doc["apSsid"] = cfg_->apSsid;
    doc["apHasPass"] = (cfg_->apPass[0] != '\0');
    doc["staSsid"] = cfg_->staSsid;
    doc["otaCheckUrl"] = cfg_->otaCheckUrl;
    doc["mode"] = static_cast<uint8_t>(cfg_->mode);
    doc["dimMode"] = static_cast<uint8_t>(cfg_->dimMode);
    doc["manualNight"] = cfg_->manualNight;
    doc["dayBrightness"] = cfg_->dayBrightness;
    doc["nightBrightness"] = cfg_->nightBrightness;
    doc["theme"] = static_cast<uint8_t>(cfg_->theme);
    char hexBuf[8];
    formatHexRgb(cfg_->customAccentRgb, hexBuf, sizeof(hexBuf));
    doc["customAccent"] = hexBuf;
    formatHexRgb(cfg_->customEyeRgb, hexBuf, sizeof(hexBuf));
    doc["customEye"] = hexBuf;
    doc["faceStyle"] = static_cast<uint8_t>(cfg_->faceStyle);
    doc["gifPack"] = cfg_->gifPack;
    doc["rotation"] = cfg_->rotation;
    doc["autoOffMinutes"] = cfg_->autoOffMinutes;
    doc["brakeThresholdG"] = cfg_->brakeThresholdG;
    doc["accelThresholdG"] = cfg_->accelThresholdG;
    doc["cornerThresholdG"] = cfg_->cornerThresholdG;
    doc["flipLon"] = cfg_->flipLon;
    doc["flipLat"] = cfg_->flipLat;
    doc["danceEnabled"] = cfg_->danceEnabled;
    doc["danceStyle"] = static_cast<uint8_t>(cfg_->danceStyle);
    doc["micSensitivity"] = cfg_->micSensitivity;
    doc["chimeEnabled"] = cfg_->chimeEnabled;
    doc["chimeFreqHz"] = cfg_->chimeFreqHz;
    doc["speedUnit"] = static_cast<uint8_t>(cfg_->speedUnit);
    doc["highwayThresholdKmh"] = cfg_->highwayThresholdKmh;
    doc["buzzerEnabled"] = cfg_->buzzerEnabled;

    String out;
    serializeJson(doc, out);
    server_.send(200, "application/json", out);
}

void WebPortal::handlePostConfig() {
    activityFlag_ = true;
    if (!server_.hasArg("plain")) {
        server_.send(400, "application/json", "{\"ok\":false,\"error\":\"Missing JSON body\"}");
        return;
    }

    JsonDocument doc;
    const DeserializationError err = deserializeJson(doc, server_.arg("plain"));
    if (err) {
        server_.send(400, "application/json", "{\"ok\":false,\"error\":\"Invalid JSON\"}");
        return;
    }

    char prevApSsid[33];
    std::strncpy(prevApSsid, cfg_->apSsid, sizeof(prevApSsid) - 1);
    prevApSsid[sizeof(prevApSsid) - 1] = '\0';

    char prevApPass[65];
    std::strncpy(prevApPass, cfg_->apPass, sizeof(prevApPass) - 1);
    prevApPass[sizeof(prevApPass) - 1] = '\0';

    char prevStaSsid[33];
    std::strncpy(prevStaSsid, cfg_->staSsid, sizeof(prevStaSsid) - 1);
    prevStaSsid[sizeof(prevStaSsid) - 1] = '\0';

    if (!doc["apSsid"].isNull()) {
        copyJsonString(doc["apSsid"], cfg_->apSsid, sizeof(cfg_->apSsid));
    }
    if (!doc["apPass"].isNull()) {
        const char* p = doc["apPass"].as<const char*>();
        const size_t plen = (p != nullptr) ? std::strlen(p) : 0u;
        if (plen > 0u && plen < 8u) {
            server_.send(400, "application/json", "{\"ok\":false,\"error\":\"AP password must be 8+ characters or blank for open\"}");
            return;
        }
        copyJsonString(doc["apPass"], cfg_->apPass, sizeof(cfg_->apPass));
    }
    if (!doc["staSsid"].isNull()) {
        copyJsonString(doc["staSsid"], cfg_->staSsid, sizeof(cfg_->staSsid));
        if (cfg_->staSsid[0] == '\0') {
            cfg_->staPass[0] = '\0';
        }
    }
    if (!doc["staPass"].isNull()) {
        copyJsonString(doc["staPass"], cfg_->staPass, sizeof(cfg_->staPass));
    }
    if (!doc["otaCheckUrl"].isNull()) {
        copyJsonString(doc["otaCheckUrl"], cfg_->otaCheckUrl, sizeof(cfg_->otaCheckUrl));
    }

    if (!doc["mode"].isNull()) {
        cfg_->mode = static_cast<DisplayMode>(doc["mode"].as<uint8_t>());
    }
    if (!doc["dimMode"].isNull()) {
        cfg_->dimMode = static_cast<DimMode>(doc["dimMode"].as<uint8_t>());
    }
    if (!doc["manualNight"].isNull()) {
        cfg_->manualNight = doc["manualNight"].as<bool>();
    }
    if (!doc["dayBrightness"].isNull()) {
        cfg_->dayBrightness = doc["dayBrightness"].as<uint8_t>();
    }
    if (!doc["nightBrightness"].isNull()) {
        cfg_->nightBrightness = doc["nightBrightness"].as<uint8_t>();
    }
    if (!doc["theme"].isNull()) {
        cfg_->theme = static_cast<ThemeId>(doc["theme"].as<uint8_t>());
    }
    if (!doc["customAccent"].isNull()) {
        uint32_t rgb = 0;
        if (parseHexRgb(doc["customAccent"].as<const char*>(), rgb)) {
            cfg_->customAccentRgb = rgb;
        }
    }
    if (!doc["customEye"].isNull()) {
        uint32_t rgb = 0;
        if (parseHexRgb(doc["customEye"].as<const char*>(), rgb)) {
            cfg_->customEyeRgb = rgb;
        }
    }
    if (!doc["faceStyle"].isNull()) {
        cfg_->faceStyle = static_cast<FaceStyle>(doc["faceStyle"].as<uint8_t>());
    }
    if (!doc["rotation"].isNull()) {
        cfg_->rotation = doc["rotation"].as<uint8_t>();
    }
    if (!doc["autoOffMinutes"].isNull()) {
        cfg_->autoOffMinutes = doc["autoOffMinutes"].as<uint16_t>();
    }

    if (!doc["brakeThresholdG"].isNull()) {
        cfg_->brakeThresholdG = doc["brakeThresholdG"].as<float>();
    }
    if (!doc["accelThresholdG"].isNull()) {
        cfg_->accelThresholdG = doc["accelThresholdG"].as<float>();
    }
    if (!doc["cornerThresholdG"].isNull()) {
        cfg_->cornerThresholdG = doc["cornerThresholdG"].as<float>();
    }
    if (!doc["flipLon"].isNull()) {
        cfg_->flipLon = doc["flipLon"].as<bool>();
    }
    if (!doc["flipLat"].isNull()) {
        cfg_->flipLat = doc["flipLat"].as<bool>();
    }

    if (!doc["danceEnabled"].isNull()) {
        cfg_->danceEnabled = doc["danceEnabled"].as<bool>();
    }
    if (!doc["danceStyle"].isNull()) {
        cfg_->danceStyle = static_cast<DanceStyle>(doc["danceStyle"].as<uint8_t>());
    }
    if (!doc["micSensitivity"].isNull()) {
        cfg_->micSensitivity = doc["micSensitivity"].as<float>();
    }
    if (!doc["chimeEnabled"].isNull()) {
        cfg_->chimeEnabled = doc["chimeEnabled"].as<bool>();
    }
    if (!doc["chimeFreqHz"].isNull()) {
        cfg_->chimeFreqHz = doc["chimeFreqHz"].as<uint16_t>();
    }
    if (!doc["speedUnit"].isNull()) {
        cfg_->speedUnit = static_cast<SpeedUnit>(doc["speedUnit"].as<uint8_t>());
    }
    if (!doc["highwayThresholdKmh"].isNull()) {
        cfg_->highwayThresholdKmh = doc["highwayThresholdKmh"].as<float>();
    }
    if (!doc["buzzerEnabled"].isNull()) {
        cfg_->buzzerEnabled = doc["buzzerEnabled"].as<bool>();
    }

    sanitizeConfig(*cfg_);
    store_->save(*cfg_);

    const bool apChanged = (std::strcmp(prevApSsid, cfg_->apSsid) != 0) ||
                           (std::strcmp(prevApPass, cfg_->apPass) != 0);

    if (std::strcmp(prevStaSsid, cfg_->staSsid) != 0 || !doc["staPass"].isNull()) {
        applyStaConnection();
    }

    if (apChanged) {
        server_.send(200, "application/json", "{\"ok\":true,\"rebooting\":true}");
        pendingReboot_ = true;
        rebootAtMs_ = millis() + 800u;
    } else {
        server_.send(200, "application/json", "{\"ok\":true}");
    }
}

void WebPortal::applyStaConnection() {
    if (cfg_->staSsid[0] != '\0') {
        WiFi.mode(WIFI_AP_STA);
        WiFi.begin(cfg_->staSsid, cfg_->staPass);
    } else {
        WiFi.disconnect(false);
        WiFi.mode(WIFI_AP);
    }
}

void WebPortal::handleCalibrate() {
    activityFlag_ = true;
    if (sensors_->calibrateImuNow(*cfg_)) {
        store_->save(*cfg_);
        buzzer_->play(SoundEvent::CalibrateOk);
        server_.send(200, "application/json", "{\"ok\":true}");
    } else {
        server_.send(400, "application/json", "{\"ok\":false,\"error\":\"IMU not detected\"}");
    }
}

bool WebPortal::consumeSimReset() {
    const bool r = simResetFlag_;
    simResetFlag_ = false;
    return r;
}

void WebPortal::handleSimulate() {
    activityFlag_ = true;
    if (!server_.hasArg("plain")) {
        server_.send(400, "application/json", "{\"ok\":false,\"error\":\"Missing JSON body\"}");
        return;
    }

    JsonDocument doc;
    if (deserializeJson(doc, server_.arg("plain"))) {
        server_.send(400, "application/json", "{\"ok\":false,\"error\":\"Invalid JSON\"}");
        return;
    }

    const char* action = doc["action"] | "";
    const uint32_t nowMs = millis();
    SimulatorOverride& sim = sensors_->simulator();

    if (std::strcmp(action, "brake") == 0) {
        sim.clearReactions();
        simResetFlag_ = true;
        sim.triggerBrake(nowMs, 2000u, -std::max(0.8f, cfg_->brakeThresholdG * 1.35f));
    } else if (std::strcmp(action, "scared") == 0) {
        sim.clearReactions();
        simResetFlag_ = true;
        sim.triggerScared(nowMs, 2500u, -std::max(1.15f, cfg_->brakeThresholdG * 2.1f));
    } else if (std::strcmp(action, "surprised") == 0) {
        sim.clearReactions();
        simResetFlag_ = true;
        sim.triggerSurprised(nowMs);
    } else if (std::strcmp(action, "chime") == 0) {
        sim.clearReactions();
        simResetFlag_ = true;
        sim.triggerChime(nowMs);
    } else if (std::strcmp(action, "accel") == 0) {
        sim.clearReactions();
        simResetFlag_ = true;
        sim.triggerAccel(nowMs, 2000u, std::max(0.7f, cfg_->accelThresholdG * 1.35f));
    } else if (std::strcmp(action, "left") == 0) {
        sim.clearReactions();
        simResetFlag_ = true;
        sim.triggerCorner(-std::max(0.95f, cfg_->cornerThresholdG * 1.35f), nowMs);
    } else if (std::strcmp(action, "right") == 0) {
        sim.clearReactions();
        simResetFlag_ = true;
        sim.triggerCorner(std::max(0.95f, cfg_->cornerThresholdG * 1.35f), nowMs);
    } else if (std::strcmp(action, "dance") == 0) {
        if (!doc["danceStyle"].isNull()) {
            cfg_->danceStyle = static_cast<DanceStyle>(doc["danceStyle"].as<uint8_t>());
            sanitizeConfig(*cfg_);
            store_->save(*cfg_);
        }
        sim.clearReactions();
        simResetFlag_ = true;
        sim.triggerDance(nowMs);
    } else if (std::strcmp(action, "speed") == 0) {
        float kmh = 0.0f;
        if (!doc["speedKmh"].isNull()) {
            kmh = doc["speedKmh"].as<float>();
        } else if (!doc["speedMph"].isNull()) {
            kmh = doc["speedMph"].as<float>() * 1.60934f;
        }
        sim.setSpeedKmh(kmh, nowMs);
    } else if (std::strcmp(action, "clear") == 0) {
        sim.clear();
        simResetFlag_ = true;
    } else {
        server_.send(400, "application/json", "{\"ok\":false,\"error\":\"Unknown simulate action\"}");
        return;
    }

    server_.send(200, "application/json", "{\"ok\":true}");
}

void WebPortal::handleChimeLearn() {
    activityFlag_ = true;
    sensors_->startChimeLearn(millis());
    server_.send(200, "application/json", "{\"ok\":true}");
}

void WebPortal::handleOtaUpload() {
    activityFlag_ = true;
    HTTPUpload& upload = server_.upload();

    if (upload.status == UPLOAD_FILE_START) {
        otaMagicChecked_ = false;
        otaStarted_ = false;
        otaSuccess_ = false;
        otaError_.clear();
    } else if (upload.status == UPLOAD_FILE_WRITE) {
        if (!otaError_.empty()) {
            return;
        }
        if (!otaMagicChecked_) {
            if (upload.currentSize == 0) {
                return;
            }
            otaMagicChecked_ = true;
            if (upload.buf[0] != 0xE9) {
                otaError_ = "Invalid firmware image (missing 0xE9 ESP32 magic byte)";
                return;
            }
            if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
                otaError_ = Update.errorString();
                return;
            }
            otaStarted_ = true;
        }
        if (otaStarted_) {
            if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
                otaError_ = Update.errorString();
            }
        }
    } else if (upload.status == UPLOAD_FILE_END) {
        if (otaStarted_ && otaError_.empty()) {
            if (Update.end(true)) {
                otaSuccess_ = true;
            } else {
                otaError_ = Update.errorString();
            }
        } else if (otaStarted_) {
            Update.abort();
        }
    } else if (upload.status == UPLOAD_FILE_ABORTED) {
        if (otaStarted_) {
            Update.abort();
        }
        if (otaError_.empty()) {
            otaError_ = "Upload aborted";
        }
    }
}

void WebPortal::handleOtaFinish() {
    JsonDocument doc;
    if (otaSuccess_) {
        doc["ok"] = true;
        doc["message"] = "Firmware uploaded. Rebooting...";
        String out;
        serializeJson(doc, out);
        server_.send(200, "application/json", out);
        pendingReboot_ = true;
        rebootAtMs_ = millis() + 600u;
    } else {
        doc["ok"] = false;
        doc["error"] = otaError_.empty() ? "Firmware update failed" : otaError_.c_str();
        String out;
        serializeJson(doc, out);
        server_.send(400, "application/json", out);
    }
}

void WebPortal::handleOtaCheck() {
    activityFlag_ = true;
    JsonDocument doc;
    doc["currentVersion"] = AppVersion::kFirmwareVersion;
    doc["board"] = AppVersion::kBoardTarget;
    doc["updateAvailable"] = false;

    if (WiFi.status() != WL_CONNECTED) {
        doc["ok"] = false;
        doc["connected"] = false;
        doc["message"] = "STA Wi-Fi not connected. Configure a hotspot/router in Settings or upload a .bin file manually.";
        String out;
        serializeJson(doc, out);
        server_.send(200, "application/json", out);
        return;
    }

    const char* checkUrl = (cfg_->otaCheckUrl[0] != '\0') ? cfg_->otaCheckUrl : AppVersion::kDefaultOtaManifestUrl;
    if (std::strncmp(checkUrl, "https://", 8) == 0 && !hasTlsHeap()) {
        doc["ok"] = false;
        doc["connected"] = true;
        doc["message"] = "Low contiguous RAM for HTTPS. Reboot Dottie and retry.";
        String out;
        serializeJson(doc, out);
        server_.send(200, "application/json", out);
        return;
    }
    WiFiClientSecure tlsClient;
    HTTPClient http;
    if (!openHttpsGet(tlsClient, http, checkUrl, 8000u)) {
        doc["ok"] = false;
        doc["connected"] = true;
        doc["message"] = "Invalid OTA Check URL.";
        String out;
        serializeJson(doc, out);
        server_.send(200, "application/json", out);
        return;
    }

    const int code = http.GET();
    if (code == HTTP_CODE_OK) {
        String body = http.getString();
        JsonDocument manifest;
        if (!deserializeJson(manifest, body)) {
            const char* latestVer = manifest["version"] | "";
            const char* notes = manifest["notes"] | "";
            const char* dlUrl = manifest["targets"][AppVersion::kBoardTarget]["url"] | "";

            doc["ok"] = true;
            doc["connected"] = true;
            doc["latestVersion"] = latestVer;
            doc["notes"] = notes;
            doc["downloadUrl"] = dlUrl;

            const bool newer = (latestVer[0] != '\0') &&
                               (OtaManifest::compareSemver(latestVer, AppVersion::kFirmwareVersion) > 0);
            const bool validUrl = OtaManifest::isSafeHttpUrl(dlUrl);
            doc["updateAvailable"] = (newer && validUrl);
            if (validUrl) {
                remoteOtaUrl_ = dlUrl;
                remoteOtaVersion_ = latestVer;
            }
            if (newer && validUrl) {
                doc["message"] = String("Update available: v") + latestVer +
                                 (notes[0] != '\0' ? (String(" — ") + notes) : String(""));
            } else if (latestVer[0] != '\0') {
                doc["message"] = String("Up to date (v") + AppVersion::kFirmwareVersion +
                                 ", latest v" + latestVer + ").";
            } else {
                doc["message"] = "Manifest missing version field.";
            }
        } else {
            if (body.length() > 140) {
                body = body.substring(0, 140) + "...";
            }
            doc["ok"] = true;
            doc["connected"] = true;
            doc["message"] = String("HTTP 200 (non-JSON): ") + body;
        }
    } else if (code > 0) {
        doc["ok"] = false;
        doc["connected"] = true;
        doc["httpCode"] = code;
        doc["message"] = String("HTTP ") + code + " from manifest URL.";
    } else {
        doc["ok"] = false;
        doc["connected"] = true;
        doc["message"] = String("Request failed: ") + http.errorToString(code);
    }
    http.end();

    String out;
    serializeJson(doc, out);
    server_.send(200, "application/json", out);
}

void WebPortal::handleOtaRemoteInstall() {
    activityFlag_ = true;
    JsonDocument doc;
    if (WiFi.status() != WL_CONNECTED) {
        doc["ok"] = false;
        doc["error"] = "STA Wi-Fi not connected";
        String out;
        serializeJson(doc, out);
        server_.send(400, "application/json", out);
        return;
    }

    std::string targetUrl = remoteOtaUrl_;
    if (server_.hasArg("plain")) {
        JsonDocument body;
        if (!deserializeJson(body, server_.arg("plain")) && !body["url"].isNull()) {
            const char* u = body["url"].as<const char*>();
            if (u != nullptr && u[0] != '\0') {
                targetUrl = u;
            }
        }
    }

    if (!OtaManifest::isSafeHttpUrl(targetUrl.c_str())) {
        doc["ok"] = false;
        doc["error"] = "No valid firmware URL. Run Check GitHub Updates first.";
        String out;
        serializeJson(doc, out);
        server_.send(400, "application/json", out);
        return;
    }

    if (gifPlayer_ != nullptr) {
        gifPlayer_->closeActive();
    }

    if (std::strncmp(targetUrl.c_str(), "https://", 8) == 0 && !hasTlsHeap()) {
        doc["ok"] = false;
        doc["error"] = "Low contiguous RAM for HTTPS. Reboot Dottie and retry.";
        String out;
        serializeJson(doc, out);
        server_.send(400, "application/json", out);
        return;
    }

    WiFiClientSecure tlsClient;
    HTTPClient http;
    if (!openHttpsGet(tlsClient, http, targetUrl.c_str(), 15000u)) {
        doc["ok"] = false;
        doc["error"] = "Invalid OTA download URL";
        String out;
        serializeJson(doc, out);
        server_.send(400, "application/json", out);
        return;
    }

    const int code = http.GET();
    if (code != HTTP_CODE_OK) {
        const String err = (code > 0) ? (String("HTTP ") + code) : http.errorToString(code);
        http.end();
        doc["ok"] = false;
        doc["error"] = err;
        String out;
        serializeJson(doc, out);
        server_.send(400, "application/json", out);
        return;
    }

    const int contentLen = http.getSize();
    WiFiClient* stream = http.getStreamPtr();
    if (stream == nullptr || !Update.begin(contentLen > 0 ? static_cast<size_t>(contentLen) : UPDATE_SIZE_UNKNOWN)) {
        const String err = Update.errorString();
        http.end();
        doc["ok"] = false;
        doc["error"] = err.length() ? err : "Update.begin failed";
        String out;
        serializeJson(doc, out);
        server_.send(400, "application/json", out);
        return;
    }

    uint8_t buf[1024];
    bool magicChecked = false;
    bool ok = true;
    String errMsg;
    uint32_t lastDataMs = millis();
    int remaining = contentLen;

    while ((http.connected() || stream->available() > 0) && (remaining > 0 || remaining == -1)) {
        const size_t avail = static_cast<size_t>(stream->available());
        if (avail > 0u) {
            const size_t toRead = std::min(avail, sizeof(buf));
            const int n = stream->readBytes(buf, toRead);
            if (n > 0) {
                lastDataMs = millis();
                if (!magicChecked) {
                    magicChecked = true;
                    if (buf[0] != 0xE9) {
                        ok = false;
                        errMsg = "Invalid firmware image (missing 0xE9 magic byte)";
                        break;
                    }
                }
                if (Update.write(buf, static_cast<size_t>(n)) != static_cast<size_t>(n)) {
                    ok = false;
                    errMsg = Update.errorString();
                    break;
                }
                if (remaining > 0) {
                    remaining -= n;
                }
                yield();
            }
        } else {
            if (static_cast<uint32_t>(millis() - lastDataMs) > 12000u) {
                ok = false;
                errMsg = "Download timed out";
                break;
            }
            delay(2);
        }
    }

    if (ok && contentLen > 0 && remaining > 0) {
        ok = false;
        errMsg = "Incomplete firmware download";
    }
    if (ok && !magicChecked) {
        ok = false;
        errMsg = "Empty firmware response";
    }
    if (ok && !Update.end(true)) {
        ok = false;
        errMsg = Update.errorString();
    } else if (!ok) {
        Update.abort();
    }
    http.end();
    tlsClient.stop();

    if (ok) {
        doc["ok"] = true;
        doc["message"] = "Firmware updated from GitHub! Rebooting...";
        String out;
        serializeJson(doc, out);
        server_.send(200, "application/json", out);
        pendingReboot_ = true;
        rebootAtMs_ = millis() + 600u;
    } else {
        doc["ok"] = false;
        doc["error"] = errMsg.length() ? errMsg : "Remote OTA failed";
        String out;
        serializeJson(doc, out);
        server_.send(400, "application/json", out);
    }
}

void WebPortal::handleGetGifs() {
    JsonDocument doc;
    fs::FS* fs = (gifPlayer_ != nullptr) ? gifPlayer_->storageFs() : nullptr;
    doc["storage"] = (gifPlayer_ != nullptr) ? gifPlayer_->storageName() : "LittleFS";
    doc["sdPresent"] = (gifPlayer_ != nullptr) && gifPlayer_->isSdActive();
    doc["totalBytes"] = (gifPlayer_ != nullptr) ? gifPlayer_->totalBytes() : 0ull;
    doc["usedBytes"] = (gifPlayer_ != nullptr) ? gifPlayer_->usedBytes() : 0ull;
    doc["activePack"] = cfg_->gifPack;

    JsonArray packsArr = doc["installedPacks"].to<JsonArray>();
    if (fs != nullptr && fs->exists("/gifs")) {
        fs::File root = fs->open("/gifs");
        if (root && root.isDirectory()) {
            fs::File entry = root.openNextFile();
            while (entry) {
                if (entry.isDirectory()) {
                    const char* rawName = entry.name();
                    const char* base = std::strrchr(rawName, '/');
                    const char* packName = (base != nullptr) ? (base + 1) : rawName;
                    if (GifSlot::isValidPackId(packName)) {
                        packsArr.add(packName);
                    }
                }
                entry.close();
                entry = root.openNextFile();
            }
            root.close();
        }
    }

    JsonArray arr = doc["slots"].to<JsonArray>();
    char path[64];
    for (size_t i = 0; i < GifSlot::kSlotCount; ++i) {
        const char* name = GifSlot::slotName(i);
        GifSlot::formatPackGifPath(cfg_->gifPack, name, path, sizeof(path));
        JsonObject obj = arr.add<JsonObject>();
        obj["name"] = name;
        bool exists = (fs != nullptr) && (path[0] != '\0') && fs->exists(path);
        if (!exists && fs != nullptr && cfg_->gifPack[0] == '\0' && gifPlayer_ != nullptr && gifPlayer_->isSdActive()) {
            std::snprintf(path, sizeof(path), "/%s.gif", name);
            exists = fs->exists(path);
        }
        obj["exists"] = exists;
        if (exists) {
            fs::File f = fs->open(path, "r");
            obj["size"] = f ? static_cast<uint32_t>(f.size()) : 0u;
            if (f) {
                f.close();
            }
        } else {
            obj["size"] = 0u;
        }
    }

    String out;
    serializeJson(doc, out);
    server_.send(200, "application/json", out);
}

void WebPortal::handleGifUpload() {
    activityFlag_ = true;
    HTTPUpload& upload = server_.upload();
    fs::FS* fs = (gifPlayer_ != nullptr) ? gifPlayer_->storageFs() : nullptr;

    if (upload.status == UPLOAD_FILE_START) {
        gifUploadSlot_[0] = '\0';
        gifUploadValid_ = false;
        gifUploadSuccess_ = false;
        gifUploadError_.clear();
        if (gifUploadFile_) {
            gifUploadFile_.close();
        }

        if (fs == nullptr) {
            gifUploadError_ = "GIF storage not mounted";
            return;
        }

        const String slotArg = server_.arg("slot");
        if (!GifSlot::isValidSlotName(slotArg.c_str())) {
            gifUploadError_ = "Invalid GIF slot name";
            return;
        }
        std::strncpy(gifUploadSlot_, slotArg.c_str(), sizeof(gifUploadSlot_) - 1);
        gifUploadSlot_[sizeof(gifUploadSlot_) - 1] = '\0';

        if (!fs->exists("/gifs")) {
            fs->mkdir("/gifs");
        }
    } else if (upload.status == UPLOAD_FILE_WRITE) {
        if (!gifUploadError_.empty() || upload.currentSize == 0 || fs == nullptr) {
            return;
        }

        if (!gifUploadValid_) {
            if (!GifSlot::isValidGifHeader(upload.buf, upload.currentSize)) {
                gifUploadError_ = "Invalid GIF file (expected GIF87a/GIF89a header)";
                return;
            }
            const uint64_t tot = gifPlayer_->totalBytes();
            const uint64_t used = gifPlayer_->usedBytes();
            const uint64_t freeBytes = (tot > used) ? (tot - used) : 0ull;
            if (freeBytes < 16384ull) {
                gifUploadError_ = "Storage full";
                return;
            }
            char tmpPath[40];
            std::snprintf(tmpPath, sizeof(tmpPath), "/gifs/%s.tmp", gifUploadSlot_);
            gifUploadFile_ = fs->open(tmpPath, "w");
            if (!gifUploadFile_) {
                gifUploadError_ = "Failed to open destination file";
                return;
            }
            gifUploadValid_ = true;
        }

        if (gifUploadFile_) {
            const size_t written = gifUploadFile_.write(upload.buf, upload.currentSize);
            if (written != upload.currentSize) {
                gifUploadError_ = "Write failed (storage full?)";
                gifUploadFile_.close();
                char tmpPath[40];
                std::snprintf(tmpPath, sizeof(tmpPath), "/gifs/%s.tmp", gifUploadSlot_);
                fs->remove(tmpPath);
            }
        }
    } else if (upload.status == UPLOAD_FILE_END) {
        if (gifUploadFile_) {
            gifUploadFile_.close();
        }
        if (fs != nullptr && gifUploadError_.empty() && gifUploadValid_) {
            if (gifPlayer_ != nullptr) {
                gifPlayer_->closeActive();
            }
            char tmpPath[40];
            char dstPath[32];
            std::snprintf(tmpPath, sizeof(tmpPath), "/gifs/%s.tmp", gifUploadSlot_);
            GifSlot::formatGifPath(gifUploadSlot_, dstPath, sizeof(dstPath));
            if (fs->exists(dstPath)) {
                fs->remove(dstPath);
            }
            if (fs->rename(tmpPath, dstPath)) {
                gifUploadSuccess_ = true;
                if (cfg_->gifPack[0] != '\0') {
                    cfg_->gifPack[0] = '\0';
                    store_->save(*cfg_);
                }
            } else {
                fs->remove(tmpPath);
                gifUploadError_ = "Failed to finalize GIF file";
            }
        } else if (fs != nullptr && gifUploadSlot_[0] != '\0') {
            char tmpPath[40];
            std::snprintf(tmpPath, sizeof(tmpPath), "/gifs/%s.tmp", gifUploadSlot_);
            if (fs->exists(tmpPath)) {
                fs->remove(tmpPath);
            }
        }
    } else if (upload.status == UPLOAD_FILE_ABORTED) {
        if (gifUploadFile_) {
            gifUploadFile_.close();
        }
        if (fs != nullptr && gifUploadSlot_[0] != '\0') {
            char tmpPath[40];
            std::snprintf(tmpPath, sizeof(tmpPath), "/gifs/%s.tmp", gifUploadSlot_);
            if (fs->exists(tmpPath)) {
                fs->remove(tmpPath);
            }
        }
        if (gifUploadError_.empty()) {
            gifUploadError_ = "GIF upload aborted";
        }
    }
}

void WebPortal::handleGifUploadFinish() {
    JsonDocument doc;
    if (gifUploadSuccess_) {
        doc["ok"] = true;
        doc["slot"] = gifUploadSlot_;
        String out;
        serializeJson(doc, out);
        server_.send(200, "application/json", out);
    } else {
        doc["ok"] = false;
        doc["error"] = gifUploadError_.empty() ? "GIF upload failed" : gifUploadError_.c_str();
        String out;
        serializeJson(doc, out);
        server_.send(400, "application/json", out);
    }
}

void WebPortal::handleGifDelete() {
    activityFlag_ = true;
    if (!server_.hasArg("plain")) {
        server_.send(400, "application/json", "{\"ok\":false,\"error\":\"Missing JSON body\"}");
        return;
    }
    JsonDocument doc;
    if (deserializeJson(doc, server_.arg("plain"))) {
        server_.send(400, "application/json", "{\"ok\":false,\"error\":\"Invalid JSON\"}");
        return;
    }
    const char* slot = doc["slot"] | "";
    if (!GifSlot::isValidSlotName(slot)) {
        server_.send(400, "application/json", "{\"ok\":false,\"error\":\"Invalid slot\"}");
        return;
    }
    fs::FS* fs = (gifPlayer_ != nullptr) ? gifPlayer_->storageFs() : nullptr;
    if (gifPlayer_ != nullptr) {
        gifPlayer_->closeActive();
    }
    char path[32];
    GifSlot::formatGifPath(slot, path, sizeof(path));
    if (fs != nullptr && fs->exists(path)) {
        fs->remove(path);
    } else if (fs != nullptr && cfg_->gifPack[0] == '\0' && gifPlayer_ != nullptr && gifPlayer_->isSdActive()) {
        std::snprintf(path, sizeof(path), "/%s.gif", slot);
        if (fs->exists(path)) {
            fs->remove(path);
        }
    }
    server_.send(200, "application/json", "{\"ok\":true}");
}

void WebPortal::handlePacksList() {
    activityFlag_ = true;
    JsonDocument doc;
    if (WiFi.status() != WL_CONNECTED) {
        doc["ok"] = false;
        doc["connected"] = false;
        doc["error"] = "STA Wi-Fi not connected. Set your hotspot/router in Settings first.";
        String out;
        serializeJson(doc, out);
        server_.send(200, "application/json", out);
        return;
    }

    if (!hasTlsHeap()) {
        doc["ok"] = false;
        doc["connected"] = true;
        doc["error"] = "Low contiguous RAM for HTTPS. Reboot Dottie and retry.";
        String out;
        serializeJson(doc, out);
        server_.send(200, "application/json", out);
        return;
    }

    WiFiClientSecure tlsClient;
    HTTPClient http;
    if (!openHttpsGet(tlsClient, http, AppVersion::kDefaultPacksIndexUrl, 8000u)) {
        doc["ok"] = false;
        doc["error"] = "Failed to open GitHub packs index.";
        String out;
        serializeJson(doc, out);
        server_.send(200, "application/json", out);
        return;
    }

    const int code = http.GET();
    if (code != HTTP_CODE_OK) {
        doc["ok"] = false;
        doc["connected"] = true;
        doc["error"] = (code > 0) ? (String("HTTP ") + code) : http.errorToString(code);
        http.end();
        String out;
        serializeJson(doc, out);
        server_.send(200, "application/json", out);
        return;
    }

    const String body = http.getString();
    http.end();

    JsonDocument indexDoc;
    if (deserializeJson(indexDoc, body)) {
        doc["ok"] = false;
        doc["error"] = "Invalid packs index JSON.";
        String out;
        serializeJson(doc, out);
        server_.send(200, "application/json", out);
        return;
    }

    fs::FS* fs = (gifPlayer_ != nullptr) ? gifPlayer_->storageFs() : nullptr;
    doc["ok"] = true;
    doc["connected"] = true;
    doc["baseUrl"] = AppVersion::kDefaultPacksBaseUrl;
    JsonArray outPacks = doc["packs"].to<JsonArray>();
    JsonArrayConst inPacks = indexDoc["packs"].as<JsonArrayConst>();
    for (JsonObjectConst p : inPacks) {
        const char* id = p["id"] | "";
        if (!GifSlot::isValidPackId(id)) {
            continue;
        }
        JsonObject dst = outPacks.add<JsonObject>();
        dst["id"] = id;
        dst["name"] = p["name"] | id;
        dst["desc"] = p["desc"] | "";
        dst["installed"] = isPackInstalled(fs, id);
        dst["slots"] = p["slots"];
    }

    String out;
    serializeJson(doc, out);
    server_.send(200, "application/json", out);
}

void WebPortal::handlePacksPreview() {
    activityFlag_ = true;
    String idStr = server_.arg("id");
    String slotStr = server_.hasArg("slot") ? server_.arg("slot") : String("idle");
    if (!GifSlot::isValidPackId(idStr.c_str()) || !GifSlot::isValidSlotName(slotStr.c_str())) {
        server_.send(400, "text/plain", "Invalid pack/slot");
        return;
    }

    fs::FS* fs = (gifPlayer_ != nullptr) ? gifPlayer_->storageFs() : nullptr;
    if (fs != nullptr) {
        char localPath[64];
        GifSlot::formatPackGifPath(idStr.c_str(), slotStr.c_str(), localPath, sizeof(localPath));
        if (fs->exists(localPath)) {
            fs::File f = fs->open(localPath, "r");
            if (f) {
                server_.sendHeader("Cache-Control", "public, max-age=3600");
                server_.streamFile(f, "image/gif");
                f.close();
                return;
            }
        }
    }

    if (WiFi.status() != WL_CONNECTED || !hasTlsHeap()) {
        server_.send(503, "text/plain", "Preview unavailable");
        return;
    }

    char url[220];
    std::snprintf(url, sizeof(url), "%s%s/%s.gif", AppVersion::kDefaultPacksBaseUrl, idStr.c_str(), slotStr.c_str());

    WiFiClientSecure tlsClient;
    HTTPClient http;
    if (!openHttpsGet(tlsClient, http, url, 8000u)) {
        server_.send(502, "text/plain", "Preview connect failed");
        return;
    }

    const int code = http.GET();
    if (code != HTTP_CODE_OK) {
        http.end();
        tlsClient.stop();
        server_.send(404, "text/plain", "Preview not found");
        return;
    }

    const int contentLen = http.getSize();
    WiFiClient* stream = http.getStreamPtr();
    WiFiClient client = server_.client();
    if (stream == nullptr || !client.connected()) {
        http.end();
        tlsClient.stop();
        return;
    }

    server_.sendHeader("Cache-Control", "public, max-age=3600");
    server_.setContentLength(contentLen > 0 ? static_cast<size_t>(contentLen) : CONTENT_LENGTH_UNKNOWN);
    server_.send(200, "image/gif", "");

    uint8_t buf[1024];
    int remaining = contentLen;
    uint32_t lastDataMs = millis();
    while (client.connected() && (http.connected() || stream->available() > 0) &&
           (remaining > 0 || remaining == -1)) {
        const size_t avail = static_cast<size_t>(stream->available());
        if (avail > 0u) {
            const size_t toRead = std::min(avail, sizeof(buf));
            const int n = stream->readBytes(buf, toRead);
            if (n > 0) {
                lastDataMs = millis();
                client.write(buf, static_cast<size_t>(n));
                if (remaining > 0) {
                    remaining -= n;
                }
                yield();
            }
        } else {
            if (static_cast<uint32_t>(millis() - lastDataMs) > 6000u) {
                break;
            }
            delay(2);
        }
    }
    http.end();
    tlsClient.stop();
}

void WebPortal::handlePacksInstall() {
    activityFlag_ = true;
    JsonDocument doc;
    if (WiFi.status() != WL_CONNECTED) {
        doc["ok"] = false;
        doc["error"] = "STA Wi-Fi not connected.";
        String out;
        serializeJson(doc, out);
        server_.send(400, "application/json", out);
        return;
    }

    fs::FS* fs = (gifPlayer_ != nullptr) ? gifPlayer_->storageFs() : nullptr;
    if (fs == nullptr) {
        doc["ok"] = false;
        doc["error"] = "GIF storage not mounted.";
        String out;
        serializeJson(doc, out);
        server_.send(400, "application/json", out);
        return;
    }

    if (!server_.hasArg("plain")) {
        server_.send(400, "application/json", "{\"ok\":false,\"error\":\"Missing JSON body\"}");
        return;
    }
    JsonDocument req;
    if (deserializeJson(req, server_.arg("plain"))) {
        server_.send(400, "application/json", "{\"ok\":false,\"error\":\"Invalid JSON\"}");
        return;
    }

    const char* packId = req["id"] | "";
    if (!GifSlot::isValidPackId(packId)) {
        server_.send(400, "application/json", "{\"ok\":false,\"error\":\"Invalid pack id\"}");
        return;
    }

    if (gifPlayer_ != nullptr) {
        gifPlayer_->closeActive();
    }
    if (!hasTlsHeap()) {
        server_.send(400, "application/json", "{\"ok\":false,\"error\":\"Low contiguous RAM for HTTPS. Reboot Dottie and retry.\"}");
        return;
    }
    const uint64_t tot = gifPlayer_->totalBytes();
    const uint64_t used = gifPlayer_->usedBytes();
    const uint64_t freeBytes = (tot > used) ? (tot - used) : 0ull;
    if (freeBytes < 32768ull) {
        server_.send(400, "application/json", "{\"ok\":false,\"error\":\"Not enough free storage for GIF pack\"}");
        return;
    }
    if (!fs->exists("/gifs")) {
        fs->mkdir("/gifs");
    }
    char dirPath[40];
    std::snprintf(dirPath, sizeof(dirPath), "/gifs/%s", packId);
    const bool dirExisted = fs->exists(dirPath);
    if (!dirExisted) {
        fs->mkdir(dirPath);
    }

    uint32_t downloaded = 0;
    uint32_t failed = 0;
    WiFiClientSecure tlsClient;

    JsonArrayConst reqSlots = req["slots"].as<JsonArrayConst>();
    const size_t total = reqSlots.isNull() ? GifSlot::kSlotCount : reqSlots.size();

    for (size_t i = 0; i < total; ++i) {
        const char* slot = reqSlots.isNull() ? GifSlot::slotName(i) : (reqSlots[i] | "");
        if (!GifSlot::isValidSlotName(slot)) {
            continue;
        }

        char url[220];
        std::snprintf(url, sizeof(url), "%s%s/%s.gif", AppVersion::kDefaultPacksBaseUrl, packId, slot);

        HTTPClient http;
        if (!openHttpsGet(tlsClient, http, url, 10000u)) {
            ++failed;
            continue;
        }
        const int code = http.GET();
        if (code != HTTP_CODE_OK) {
            http.end();
            tlsClient.stop();
            ++failed;
            continue;
        }

        char tmpPath[64];
        char dstPath[64];
        std::snprintf(tmpPath, sizeof(tmpPath), "/gifs/%s/%s.tmp", packId, slot);
        GifSlot::formatPackGifPath(packId, slot, dstPath, sizeof(dstPath));

        fs::File f = fs->open(tmpPath, "w");
        if (!f) {
            http.end();
            tlsClient.stop();
            ++failed;
            continue;
        }

        WiFiClient* stream = http.getStreamPtr();
        const int contentLen = http.getSize();
        int remaining = contentLen;
        uint8_t buf[1024];
        bool headerChecked = false;
        bool slotOk = (stream != nullptr);
        uint32_t lastDataMs = millis();

        while (slotOk && (http.connected() || stream->available() > 0) && (remaining > 0 || remaining == -1)) {
            const size_t avail = static_cast<size_t>(stream->available());
            if (avail > 0u) {
                const size_t toRead = std::min(avail, sizeof(buf));
                const int n = stream->readBytes(buf, toRead);
                if (n > 0) {
                    lastDataMs = millis();
                    if (!headerChecked) {
                        headerChecked = true;
                        if (!GifSlot::isValidGifHeader(buf, static_cast<size_t>(n))) {
                            slotOk = false;
                            break;
                        }
                    }
                    if (f.write(buf, static_cast<size_t>(n)) != static_cast<size_t>(n)) {
                        slotOk = false;
                        break;
                    }
                    if (remaining > 0) {
                        remaining -= n;
                    }
                    yield();
                }
            } else {
                if (static_cast<uint32_t>(millis() - lastDataMs) > 8000u) {
                    slotOk = false;
                    break;
                }
                delay(2);
            }
        }
        if (contentLen > 0 && remaining > 0) {
            slotOk = false;
        }
        f.close();
        http.end();
        tlsClient.stop();

        if (slotOk && headerChecked) {
            if (fs->exists(dstPath)) {
                fs->remove(dstPath);
            }
            if (fs->rename(tmpPath, dstPath)) {
                ++downloaded;
            } else {
                fs->remove(tmpPath);
                ++failed;
            }
        } else {
            fs->remove(tmpPath);
            ++failed;
        }
    }

    if (downloaded > 0u) {
        std::strncpy(cfg_->gifPack, packId, sizeof(cfg_->gifPack) - 1);
        cfg_->gifPack[sizeof(cfg_->gifPack) - 1] = '\0';
        cfg_->faceStyle = FaceStyle::CustomGif;
        sanitizeConfig(*cfg_);
        store_->save(*cfg_);
        doc["ok"] = true;
        doc["id"] = packId;
        doc["downloaded"] = downloaded;
        doc["failed"] = failed;
        String out;
        serializeJson(doc, out);
        server_.send(200, "application/json", out);
    } else {
        if (!dirExisted && fs->exists(dirPath)) {
            fs->rmdir(dirPath);
        }
        doc["ok"] = false;
        doc["error"] = "Failed to download pack GIFs.";
        String out;
        serializeJson(doc, out);
        server_.send(400, "application/json", out);
    }
}

void WebPortal::handlePacksSelect() {
    activityFlag_ = true;
    if (!server_.hasArg("plain")) {
        server_.send(400, "application/json", "{\"ok\":false,\"error\":\"Missing JSON body\"}");
        return;
    }
    JsonDocument req;
    if (deserializeJson(req, server_.arg("plain"))) {
        server_.send(400, "application/json", "{\"ok\":false,\"error\":\"Invalid JSON\"}");
        return;
    }
    const char* packId = req["id"] | "";
    if (packId[0] != '\0' && !GifSlot::isValidPackId(packId)) {
        server_.send(400, "application/json", "{\"ok\":false,\"error\":\"Invalid pack id\"}");
        return;
    }
    if (gifPlayer_ != nullptr) {
        gifPlayer_->closeActive();
    }
    std::strncpy(cfg_->gifPack, packId, sizeof(cfg_->gifPack) - 1);
    cfg_->gifPack[sizeof(cfg_->gifPack) - 1] = '\0';
    sanitizeConfig(*cfg_);
    store_->save(*cfg_);
    server_.send(200, "application/json", "{\"ok\":true}");
}

void WebPortal::handlePacksDelete() {
    activityFlag_ = true;
    if (!server_.hasArg("plain")) {
        server_.send(400, "application/json", "{\"ok\":false,\"error\":\"Missing JSON body\"}");
        return;
    }
    JsonDocument req;
    if (deserializeJson(req, server_.arg("plain"))) {
        server_.send(400, "application/json", "{\"ok\":false,\"error\":\"Invalid JSON\"}");
        return;
    }
    const char* packId = req["id"] | "";
    if (!GifSlot::isValidPackId(packId)) {
        server_.send(400, "application/json", "{\"ok\":false,\"error\":\"Invalid pack id\"}");
        return;
    }

    if (gifPlayer_ != nullptr) {
        gifPlayer_->closeActive();
    }
    fs::FS* fs = (gifPlayer_ != nullptr) ? gifPlayer_->storageFs() : nullptr;
    if (fs != nullptr) {
        char path[64];
        for (size_t i = 0; i < GifSlot::kSlotCount; ++i) {
            GifSlot::formatPackGifPath(packId, GifSlot::slotName(i), path, sizeof(path));
            if (path[0] != '\0' && fs->exists(path)) {
                fs->remove(path);
            }
        }
        char dirPath[40];
        std::snprintf(dirPath, sizeof(dirPath), "/gifs/%s", packId);
        if (fs->exists(dirPath)) {
            fs->rmdir(dirPath);
        }
    }

    if (std::strcmp(cfg_->gifPack, packId) == 0) {
        cfg_->gifPack[0] = '\0';
        store_->save(*cfg_);
    }
    server_.send(200, "application/json", "{\"ok\":true}");
}

const char* WebPortal::moodName(IdleMood mood) {
    switch (mood) {
        case IdleMood::Happy:       return "Happy";
        case IdleMood::Chill:       return "Chill";
        case IdleMood::Curious:     return "Curious";
        case IdleMood::Mischievous: return "Mischievous";
        case IdleMood::Sleepy:      return "Sleepy";
        default:                    return "Happy";
    }
}

const char* WebPortal::stateName(ReactionState state) {
    switch (state) {
        case ReactionState::Idle:            return "Idle";
        case ReactionState::Sleepy:          return "Sleepy";
        case ReactionState::HighSpeed:       return "High Speed";
        case ReactionState::Dancing:         return "Dancing";
        case ReactionState::HardCornerLeft:  return "Hard Left";
        case ReactionState::HardCornerRight: return "Hard Right";
        case ReactionState::HardAccel:       return "Hard Accel";
        case ReactionState::HardBrake:       return "Hard Brake";
        case ReactionState::Surprised:       return "Surprised";
        case ReactionState::Scared:          return "Scared";
        case ReactionState::ChimeParked:     return "Chime (Parked)";
        case ReactionState::ChimeDriving:    return "Chime (Alert)";
        default:                             return "Idle";
    }
}
