#include "WebPortal.h"

#include <Arduino.h>
#include <ArduinoJson.h>
#include <ESPmDNS.h>
#include <HTTPClient.h>
#include <LittleFS.h>
#include <Update.h>
#include <WiFi.h>
#include <cstring>

#ifdef DOTTIE_BOARD_S3_185
#include "BoardS3_185.h"
#endif
#include "GifSlot.h"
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
    server_.on("/api/gifs", HTTP_GET, [this]() { handleGetGifs(); });
    server_.on("/api/gifs/upload", HTTP_POST, [this]() { handleGifUploadFinish(); }, [this]() { handleGifUpload(); });
    server_.on("/api/gifs/delete", HTTP_POST, [this]() { handleGifDelete(); });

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
    doc["rotation"] = cfg_->rotation;
    doc["autoOffMinutes"] = cfg_->autoOffMinutes;
    doc["brakeThresholdG"] = cfg_->brakeThresholdG;
    doc["accelThresholdG"] = cfg_->accelThresholdG;
    doc["cornerThresholdG"] = cfg_->cornerThresholdG;
    doc["flipLon"] = cfg_->flipLon;
    doc["flipLat"] = cfg_->flipLat;
    doc["danceEnabled"] = cfg_->danceEnabled;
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

    char prevStaSsid[33];
    std::strncpy(prevStaSsid, cfg_->staSsid, sizeof(prevStaSsid) - 1);
    prevStaSsid[sizeof(prevStaSsid) - 1] = '\0';

    if (!doc["apSsid"].isNull()) {
        copyJsonString(doc["apSsid"], cfg_->apSsid, sizeof(cfg_->apSsid));
    }
    if (!doc["apPass"].isNull()) {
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

    if (std::strcmp(prevStaSsid, cfg_->staSsid) != 0 || !doc["staPass"].isNull()) {
        applyStaConnection();
    }

    server_.send(200, "application/json", "{\"ok\":true}");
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
        sim.triggerBrake(nowMs);
    } else if (std::strcmp(action, "scared") == 0) {
        sim.triggerScared(nowMs);
    } else if (std::strcmp(action, "surprised") == 0) {
        sim.triggerSurprised(nowMs);
    } else if (std::strcmp(action, "chime") == 0) {
        sim.triggerChime(nowMs);
    } else if (std::strcmp(action, "accel") == 0) {
        sim.triggerAccel(nowMs);
    } else if (std::strcmp(action, "left") == 0) {
        sim.triggerCorner(-0.95f, nowMs);
    } else if (std::strcmp(action, "right") == 0) {
        sim.triggerCorner(0.95f, nowMs);
    } else if (std::strcmp(action, "dance") == 0) {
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
    JsonDocument doc;
    if (WiFi.status() != WL_CONNECTED) {
        doc["ok"] = false;
        doc["connected"] = false;
        doc["message"] = "STA Wi-Fi not connected. Configure a hotspot/router in Settings or upload a .bin file manually.";
        String out;
        serializeJson(doc, out);
        server_.send(200, "application/json", out);
        return;
    }

    if (cfg_->otaCheckUrl[0] == '\0') {
        doc["ok"] = false;
        doc["connected"] = true;
        doc["message"] = "No OTA Check URL configured in Settings.";
        String out;
        serializeJson(doc, out);
        server_.send(200, "application/json", out);
        return;
    }

    HTTPClient http;
    http.setTimeout(4000);
    if (!http.begin(cfg_->otaCheckUrl)) {
        doc["ok"] = false;
        doc["connected"] = true;
        doc["message"] = "Invalid OTA Check URL.";
        String out;
        serializeJson(doc, out);
        server_.send(200, "application/json", out);
        return;
    }

    const int code = http.GET();
    if (code > 0) {
        String body = http.getString();
        if (body.length() > 160) {
            body = body.substring(0, 160) + "...";
        }
        doc["ok"] = (code == HTTP_CODE_OK);
        doc["connected"] = true;
        doc["httpCode"] = code;
        doc["message"] = String("HTTP ") + code + ": " + body;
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

void WebPortal::handleGetGifs() {
    JsonDocument doc;
    fs::FS* fs = (gifPlayer_ != nullptr) ? gifPlayer_->storageFs() : nullptr;
    doc["storage"] = (gifPlayer_ != nullptr) ? gifPlayer_->storageName() : "LittleFS";
    doc["sdPresent"] = (gifPlayer_ != nullptr) && gifPlayer_->isSdActive();
    doc["totalBytes"] = (gifPlayer_ != nullptr) ? gifPlayer_->totalBytes() : 0ull;
    doc["usedBytes"] = (gifPlayer_ != nullptr) ? gifPlayer_->usedBytes() : 0ull;
    JsonArray arr = doc["slots"].to<JsonArray>();

    char path[32];
    for (size_t i = 0; i < GifSlot::kSlotCount; ++i) {
        const char* name = GifSlot::slotName(i);
        GifSlot::formatGifPath(name, path, sizeof(path));
        JsonObject obj = arr.add<JsonObject>();
        obj["name"] = name;
        const bool exists = (fs != nullptr) && (path[0] != '\0') && fs->exists(path);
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
