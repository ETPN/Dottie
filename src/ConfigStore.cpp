#include "ConfigStore.h"

#include <Preferences.h>
#include <cstring>

namespace {

constexpr const char* kNamespace = "dottie";

void copyPrefString(Preferences& prefs, const char* key, char* dst, size_t dstSize) {
    if (dstSize == 0 || !prefs.isKey(key)) {
        return;
    }
    const String val = prefs.getString(key, dst);
    std::strncpy(dst, val.c_str(), dstSize - 1);
    dst[dstSize - 1] = '\0';
}

}  // namespace

bool ConfigStore::load(DottieConfig& cfg) {
    cfg = makeDefaultConfig();

    Preferences prefs;
    if (!prefs.begin(kNamespace, true)) {
        sanitizeConfig(cfg);
        return false;
    }

    copyPrefString(prefs, "apSsid", cfg.apSsid, sizeof(cfg.apSsid));
    copyPrefString(prefs, "apPass", cfg.apPass, sizeof(cfg.apPass));
    copyPrefString(prefs, "staSsid", cfg.staSsid, sizeof(cfg.staSsid));
    copyPrefString(prefs, "staPass", cfg.staPass, sizeof(cfg.staPass));
    copyPrefString(prefs, "otaUrl", cfg.otaCheckUrl, sizeof(cfg.otaCheckUrl));

    cfg.mode = static_cast<DisplayMode>(prefs.getUChar("mode", static_cast<uint8_t>(cfg.mode)));
    cfg.dimMode = static_cast<DimMode>(prefs.getUChar("dimMode", static_cast<uint8_t>(cfg.dimMode)));
    cfg.manualNight = prefs.getBool("manNight", cfg.manualNight);
    cfg.dayBrightness = prefs.getUChar("dayBri", cfg.dayBrightness);
    cfg.nightBrightness = prefs.getUChar("nightBri", cfg.nightBrightness);
    cfg.theme = static_cast<ThemeId>(prefs.getUChar("theme", static_cast<uint8_t>(cfg.theme)));
    cfg.customAccentRgb = prefs.getUInt("cusAcc", cfg.customAccentRgb);
    cfg.customEyeRgb = prefs.getUInt("cusEye", cfg.customEyeRgb);
    cfg.faceStyle = static_cast<FaceStyle>(prefs.getUChar("faceSty", static_cast<uint8_t>(cfg.faceStyle)));
    copyPrefString(prefs, "gifPack", cfg.gifPack, sizeof(cfg.gifPack));
    cfg.rotation = prefs.getUChar("rot", cfg.rotation);
    cfg.autoOffMinutes = prefs.getUShort("autoOff", cfg.autoOffMinutes);

    cfg.brakeThresholdG = prefs.getFloat("brkThr", cfg.brakeThresholdG);
    cfg.accelThresholdG = prefs.getFloat("accThr", cfg.accelThresholdG);
    cfg.cornerThresholdG = prefs.getFloat("crnThr", cfg.cornerThresholdG);
    cfg.flipLon = prefs.getBool("flipLon", cfg.flipLon);
    cfg.flipLat = prefs.getBool("flipLat", cfg.flipLat);
    cfg.calBaseX = prefs.getFloat("calX", cfg.calBaseX);
    cfg.calBaseY = prefs.getFloat("calY", cfg.calBaseY);
    cfg.calBaseZ = prefs.getFloat("calZ", cfg.calBaseZ);

    cfg.danceEnabled = prefs.getBool("danceEn", cfg.danceEnabled);
    cfg.danceStyle = static_cast<DanceStyle>(prefs.getUChar("danceSty", static_cast<uint8_t>(cfg.danceStyle)));
    cfg.micSensitivity = prefs.getFloat("micSens", cfg.micSensitivity);
    cfg.chimeEnabled = prefs.getBool("chimeEn", cfg.chimeEnabled);
    cfg.chimeFreqHz = prefs.getUShort("chimeHz", cfg.chimeFreqHz);

    cfg.speedUnit = static_cast<SpeedUnit>(prefs.getUChar("spdUnit", static_cast<uint8_t>(cfg.speedUnit)));
    cfg.highwayThresholdKmh = prefs.getFloat("hwyThr", cfg.highwayThresholdKmh);
    cfg.buzzerEnabled = prefs.getBool("buzEn", cfg.buzzerEnabled);

    prefs.end();
    sanitizeConfig(cfg);
    return true;
}

bool ConfigStore::save(const DottieConfig& cfg) {
    DottieConfig clean = cfg;
    sanitizeConfig(clean);

    Preferences prefs;
    if (!prefs.begin(kNamespace, false)) {
        return false;
    }

    prefs.putString("apSsid", clean.apSsid);
    prefs.putString("apPass", clean.apPass);
    prefs.putString("staSsid", clean.staSsid);
    prefs.putString("staPass", clean.staPass);
    prefs.putString("otaUrl", clean.otaCheckUrl);

    prefs.putUChar("mode", static_cast<uint8_t>(clean.mode));
    prefs.putUChar("dimMode", static_cast<uint8_t>(clean.dimMode));
    prefs.putBool("manNight", clean.manualNight);
    prefs.putUChar("dayBri", clean.dayBrightness);
    prefs.putUChar("nightBri", clean.nightBrightness);
    prefs.putUChar("theme", static_cast<uint8_t>(clean.theme));
    prefs.putUInt("cusAcc", clean.customAccentRgb);
    prefs.putUInt("cusEye", clean.customEyeRgb);
    prefs.putUChar("faceSty", static_cast<uint8_t>(clean.faceStyle));
    prefs.putString("gifPack", clean.gifPack);
    prefs.putUChar("rot", clean.rotation);
    prefs.putUShort("autoOff", clean.autoOffMinutes);

    prefs.putFloat("brkThr", clean.brakeThresholdG);
    prefs.putFloat("accThr", clean.accelThresholdG);
    prefs.putFloat("crnThr", clean.cornerThresholdG);
    prefs.putBool("flipLon", clean.flipLon);
    prefs.putBool("flipLat", clean.flipLat);
    prefs.putFloat("calX", clean.calBaseX);
    prefs.putFloat("calY", clean.calBaseY);
    prefs.putFloat("calZ", clean.calBaseZ);

    prefs.putBool("danceEn", clean.danceEnabled);
    prefs.putUChar("danceSty", static_cast<uint8_t>(clean.danceStyle));
    prefs.putFloat("micSens", clean.micSensitivity);
    prefs.putBool("chimeEn", clean.chimeEnabled);
    prefs.putUShort("chimeHz", clean.chimeFreqHz);

    prefs.putUChar("spdUnit", static_cast<uint8_t>(clean.speedUnit));
    prefs.putFloat("hwyThr", clean.highwayThresholdKmh);
    prefs.putBool("buzEn", clean.buzzerEnabled);

    prefs.end();
    return true;
}

void ConfigStore::resetDefaults(DottieConfig& cfg) {
    cfg = makeDefaultConfig();
    sanitizeConfig(cfg);
    save(cfg);
}
