# Dottie (52mm Dashboard Gauge Companion) Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** Build **Dottie**, a personality-first DIY Dasai Mochi 4 dashboard companion firmware for ESP-WROOM-32 + 1.28" 240×240 GC9A01 round TFT with procedural animated faces, smooth-arc automotive gauge polish, modular IMU/Mic/GPS/Buzzer/Button support, mobile Web UI with Desk Simulator, and Wi-Fi OTA updates.

**Architecture:** Pure, platform-independent C++ logic modules (`ConfigModel`, `SolarCalc`, `ImuFilter`, `BeatDetector`, `SimulatorOverride`, `PersonalityEngine`, `BuzzerSequencer`) are separated from thin ESP32 hardware drivers (`DisplayManager`, `Renderer`, `ConfigStore`, `SensorHub`, `BuzzerAudio`, `WebPortal`) so every core algorithm is unit-tested cleanly on host/Unity before and alongside `esp32dev` firmware builds. Rendering uses a single 240×240 8-bit `TFT_eSprite` (57.6 KB) pushed over 40 MHz VSPI for flicker-free 40–60 FPS alongside Wi-Fi AP/STA and `min_spiffs.csv` dual-OTA flash partitioning.

**Tech Stack:** PlatformIO (Arduino framework for ESP32), C++17, `TFT_eSPI`, `TinyGPSPlus`, `ArduinoJson`, ESP32 `WebServer`/`Update`/`Preferences`/`ESPmDNS`, Unity test framework.

**Spec:** `docs/superpowers/specs/2026-12-13-mochi-gauge-design.md`

## Global Constraints

- Target board: `ESP-WROOM-32` (`esp32dev`), 4 MB flash, ~520 KB SRAM, no PSRAM.
- Display: 1.28" 240×240 round RGB TFT (`GC9A01`, 4-wire VSPI: `SCK=18, MOSI=23, CS=5, DC=27, RST=26, BLK=32`, 40 MHz SPI).
- Framebuffer: 8-bit color `TFT_eSprite` (240×240×1 = 57,600 bytes) — never a 16-bit full-screen sprite.
- Flash layout: `board_build.partitions = min_spiffs.csv` (~1.9 MB dual-OTA app slots).
- Conflict-free pinout: IMU I2C `SDA=21, SCL=22`; GPS UART2 `RX2=16, TX2=17`; Mic ADC1 `GPIO 34` (never ADC2); Passive Buzzer `GPIO 25`; Mode Button `GPIO 14` (`INPUT_PULLUP`).
- Plug-and-play startup: Firmware must boot and render smoothly with **only** ESP32 + GC9A01 wired (missing IMU/Mic/GPS/Button never hang or crash boot).
- Naming & Network: Device name `Dottie`, Wi-Fi AP SSID `Dottie` (`192.168.4.1`), mDNS `dottie.local`.

## Review Focus

1. **Unconnected / floating ADC1 mic pin (`GPIO 34`):** Without a mic module attached, ambient RF/60 Hz noise must not falsely trigger "Music Dancing" — `BeatDetector` must gate on minimum peak-to-peak amplitude above noise floor (tested in Task 2).
2. **Tilted 52mm dash gauge mounting (e.g. 25° pitch / 15° roll):** Gravity leakage into longitudinal/lateral axes must not lock Dottie into braking or cornering — `ImuFilter::calibrate()` must subtract/project out resting gravity so level rest reads `(0, 0)` while real braking/accel spikes register accurately (tested in Task 2).
3. **`millis()` 32-bit rollover and bumpy-road flicker:** Unsigned elapsed-time math must survive `UINT32_MAX` wrap-around, and hold/cooldown timers must prevent rapid oscillation between reactions (tested in Tasks 2 & 3).
4. **Out-of-range or corrupted NVS / Web UI settings:** Bad JSON or corrupted NVS (e.g. `brightness=0`, `brakeThreshold=0`, invalid enum) must never black out the screen or lock reactions — `sanitizeConfig()` must clamp all fields to safe bounds (tested in Task 1).
5. **Invalid GPS fix before lock & bad OTA uploads:** Unfixed GPS (`hasValidFix=false` or year `< 2024`) must safely default `SolarCalc::isNightUtc()` to `false` (Day) (tested in Task 1), and `/api/ota` must reject uploads lacking ESP32 firmware magic byte `0xE9` before flashing (verified in Task 6).

---

## File Map

- `platformio.ini` — Build environments (`esp32dev` with `min_spiffs.csv` + `TFT_eSPI` flags; `native` Unity test env).
- `include/Pins.h` — Exact GPIO constants matching the spec.
- `include/SensorSnapshot.h` — Plain structs shared between sensors, simulator, personality engine, renderer, and web API.
- `include/ConfigModel.h`, `src/ConfigModel.cpp` — `DottieConfig` struct, enums (`DisplayMode`, `DimMode`, `ThemeId`, `SpeedUnit`), defaults, and `sanitizeConfig()`.
- `include/SolarCalc.h`, `src/SolarCalc.cpp` — Pure UTC + lat/lon solar elevation angle check (`isNightUtc()`).
- `include/ImuFilter.h`, `src/ImuFilter.cpp` — Gravity calibration, axis inversion, low-pass filtering, longitudinal/lateral G extraction.
- `include/BeatDetector.h`, `src/BeatDetector.cpp` — DC-removed RMS energy, noise-floor auto-gate, rolling-average beat/dance detection.
- `include/SimulatorOverride.h`, `src/SimulatorOverride.cpp` — Timed virtual sensor overrides for Web UI Desk Simulator.
- `include/PersonalityEngine.h`, `src/PersonalityEngine.cpp` — Priority state machine, hold/cooldown timers, idle mood rotation, spring/eased `FacePose`, `SoundEvent` emission.
- `include/BuzzerSequencer.h`, `src/BuzzerSequencer.cpp` — Non-blocking melody/chirp queue and tone scheduler.
- `include/PixelIcons.h` — Compact 1-bit pixel icon bitmaps (music notes, flame, Zzz, sweat drop, GPS satellite).
- `include/DisplayManager.h`, `src/DisplayManager.cpp` — `TFT_eSPI` + 8-bit 240×240 `TFT_eSprite` + PWM backlight (`GPIO 32`).
- `include/Renderer.h`, `src/Renderer.cpp` — Boot splash, procedural Mochi face, LVGL-style smooth-arc outer HUD, Speedometer Gauge mode, 5 color themes.
- `include/ConfigStore.h`, `src/ConfigStore.cpp` — NVS `Preferences` persistence wrapper.
- `include/SensorHub.h`, `src/SensorHub.cpp` — MPU6050 I2C probe/read, ADC1 mic burst sampler, UART2 `TinyGPSPlus`, debounced mode button (`GPIO 14`), `SimulatorOverride` merge.
- `include/BuzzerAudio.h`, `src/BuzzerAudio.cpp` — ESP32 LEDC PWM output on `GPIO 25`.
- `include/WebUiHtml.h` — Embedded `PROGMEM` dark-mode mobile single-page Web UI (Dashboard, Desk Simulator, OTA, Settings).
- `include/WebPortal.h`, `src/WebPortal.cpp` — Wi-Fi AP/STA, mDNS `dottie.local`, JSON REST API, streaming `.bin` OTA upload, optional STA remote check.
- `src/main.cpp` — Boot orchestration and non-blocking main loop.
- `README.md` — BOM, wiring table, PlatformIO USB flash & Wi-Fi OTA instructions.

---

### Task 1: Project Scaffolding, Pinout, ConfigModel & SolarCalc

**Files:**
- Create: `.gitignore`, `platformio.ini`, `include/Pins.h`, `include/SensorSnapshot.h`, `include/ConfigModel.h`, `src/ConfigModel.cpp`, `include/SolarCalc.h`, `src/SolarCalc.cpp`
- Test: `test/test_config_and_solar/test_main.cpp`

**Interfaces:**
- Produces:
  - `Pins` namespace constants (`TFT_SCK=18`, `TFT_MOSI=23`, `TFT_CS=5`, `TFT_DC=27`, `TFT_RST=26`, `TFT_BLK=32`, `I2C_SDA=21`, `I2C_SCL=22`, `GPS_RX=16`, `GPS_TX=17`, `MIC_ADC=34`, `BUZZER_PWM=25`, `MODE_BTN=14`)
  - `enum class DisplayMode : uint8_t { Companion = 0, Speedometer = 1 };`
  - `enum class DimMode : uint8_t { Manual = 0, AutoGps = 1 };`
  - `enum class ThemeId : uint8_t { CyberCyan = 0, JdmRed = 1, SakuraPink = 2, MatrixGreen = 3, Amber = 4 };`
  - `enum class SpeedUnit : uint8_t { Mph = 0, Kmh = 1 };`
  - `struct DottieConfig` with defaults & `void sanitizeConfig(DottieConfig& cfg);`
  - `struct SensorSnapshot` (`lonG`, `latG`, `micLevel`, `beatDetected`, `musicActive`, `speedKmh`, `gpsFix`, `gpsSats`, `utcYear/Month/Day/Hour/Minute`, `latDeg`, `lonDeg`, `imuPresent`, `gpsPresent`, `micPresent`, `simActive`)
  - `bool SolarCalc::isNightUtc(int year, int month, int day, int hour, int minute, double latDeg, double lonDeg, bool hasValidFix);`

- [ ] **Step 1: Initialize git repo, `.gitignore`, `platformio.ini`, `include/Pins.h`, and `include/SensorSnapshot.h`**
  - Run `git init` if `.git` does not exist.
  - Create `.gitignore` ignoring `.pio/`, `.vscode/`, `*.bin`, `*.elf`.
  - Create `platformio.ini` with:
    - `[env:esp32dev]`: `platform = espressif32`, `board = esp32dev`, `framework = arduino`, `monitor_speed = 115200`, `board_build.partitions = min_spiffs.csv`, `lib_deps = bodmer/TFT_eSPI, mikalhart/TinyGPSPlus, bblanchon/ArduinoJson`, and `build_flags` defining `-DUSER_SETUP_LOADED=1 -DGC9A01_DRIVER=1 -DTFT_WIDTH=240 -DTFT_HEIGHT=240 -DTFT_SCLK=18 -DTFT_MOSI=23 -DTFT_CS=5 -DTFT_DC=27 -DTFT_RST=26 -DSPI_FREQUENCY=40000000 -DLOAD_GLCD=1 -DLOAD_FONT2=1 -DLOAD_FONT4=1 -DLOAD_FONT6=1 -DLOAD_GFXFF=1 -DSMOOTH_FONT=1`.
    - `[env:native]`: `platform = native`, `test_framework = unity`, `build_flags = -std=c++17 -DDOTTIE_NATIVE_TEST=1`.
  - Create `include/Pins.h` and `include/SensorSnapshot.h` with the exact constants and fields in `Interfaces`.
  - Ensure PlatformIO CLI (`pio`) is available (check `pio --version` or install via `python -m pip install -U platformio` if absent).

- [ ] **Step 2: Write failing tests in `test/test_config_and_solar/test_main.cpp`**
  - `test_default_config_values`: verifies defaults (`apSsid == "Dottie"`, `mode == DisplayMode::Companion`, `dimMode == DimMode::Manual`, `dayBrightness == 220`, `nightBrightness == 60`, `brakeThresholdG == 0.45f`, `accelThresholdG == 0.40f`, `cornerThresholdG == 0.45f`, `speedUnit == SpeedUnit::Mph`, `highwayThresholdKmh == 96.5f`, `buzzerEnabled == true`, `rotation == 0`).
  - `test_sanitize_clamps_unsafe_values`: sets `dayBrightness = 0`, `nightBrightness = 0`, `brakeThresholdG = 0.0f`, `accelThresholdG = 9.0f`, `rotation = 7`, `apSsid = ""`, `theme = (ThemeId)99`; calls `sanitizeConfig(cfg)`; asserts `dayBrightness >= 15`, `nightBrightness >= 5`, `brakeThresholdG >= 0.15f`, `accelThresholdG <= 2.5f`, `rotation <= 3`, `apSsid == "Dottie"`, `theme == ThemeId::CyberCyan`.
  - `test_solar_noon_is_day_and_midnight_is_night`: for New York (`40.71, -74.00`) on `2026-06-21`, asserts `isNightUtc(..., 17, 0, ..., true) == false` (local ~1 PM) and `isNightUtc(..., 4, 0, ..., true) == true` (local ~midnight).
  - `test_solar_unfixed_or_invalid_date_defaults_to_day`: asserts `hasValidFix == false` returns `false`, and `year == 2000` returns `false`.

- [ ] **Step 3: Run tests to verify failure**
  - Run: `pio test -e native -f test_config_and_solar` (if no host C++ compiler is installed, verify compilation via `pio check` / install/use available toolchain and record exact test command).
  - Expected: FAIL (missing `ConfigModel.h` / `SolarCalc.h`).

- [ ] **Step 4: Implement `ConfigModel` and `SolarCalc`**
  - Create `include/ConfigModel.h` and `src/ConfigModel.cpp` implementing `DottieConfig`, `makeDefaultConfig()`, and `sanitizeConfig(DottieConfig&)`.
  - Create `include/SolarCalc.h` and `src/SolarCalc.cpp` implementing NOAA/astronomical solar declination & hour-angle elevation calculation; return `true` when solar elevation `< -0.833°` (civil sunset), and `false` whenever `!hasValidFix`, `year < 2024`, or lat/lon out of range (`|lat| > 90`, `|lon| > 180`).

- [ ] **Step 5: Run tests to verify pass and commit**
  - Run: `pio test -e native -f test_config_and_solar`
  - Expected: 4 tests PASS.
  - Commit: `git add .gitignore platformio.ini include/ src/ test/ && git commit -m "feat: scaffold Dottie PlatformIO project, config model, and solar calc"`

---

### Task 2: Signal Processing — ImuFilter, BeatDetector & SimulatorOverride

**Files:**
- Create: `include/ImuFilter.h`, `src/ImuFilter.cpp`, `include/BeatDetector.h`, `src/BeatDetector.cpp`, `include/SimulatorOverride.h`, `src/SimulatorOverride.cpp`
- Test: `test/test_imu_and_beat/test_main.cpp`

**Interfaces:**
- Consumes: `SensorSnapshot` from Task 1
- Produces:
  - `struct ImuReading { float lonG; float latG; float vertG; };`
  - `class ImuFilter`: `void setCalibration(float baseX, float baseY, float baseZ);`, `void calibrate(float rawX, float rawY, float rawZ);`, `ImuReading update(float rawX, float rawY, float rawZ, bool flipLon, bool flipLat, float alpha = 0.35f);`
  - `struct BeatResult { float level; bool beat; bool musicActive; };`
  - `class BeatDetector`: `BeatResult processBlock(const uint16_t* samples, size_t count, float sensitivity, uint32_t nowMs);`
  - `class SimulatorOverride`: `void triggerBrake(uint32_t nowMs, uint32_t durationMs = 2000);`, `void triggerAccel(uint32_t nowMs, uint32_t durationMs = 2000);`, `void triggerCorner(float latG, uint32_t nowMs, uint32_t durationMs = 2000);`, `void triggerDance(uint32_t nowMs, uint32_t durationMs = 6000);`, `void setSpeedKmh(float kmh, uint32_t nowMs, uint32_t durationMs = 10000);`, `void clear();`, `void apply(SensorSnapshot& snap, uint32_t nowMs) const;`

- [ ] **Step 1: Write failing tests in `test/test_imu_and_beat/test_main.cpp`**
  - `test_imu_tilted_calibration_zeroes_rest_and_detects_braking`: calibrates on a 25° pitched rest vector `(sin(25°), 0, cos(25°))`, feeds rest samples -> asserts `|lonG| < 0.03f` and `|latG| < 0.03f`; then feeds a `-0.6g` braking impulse along horizontal forward -> asserts `lonG < -0.45f`.
  - `test_imu_axis_flip_inverts_sign`: verifies `flipLon = true` negates `lonG` and `flipLat = true` negates `latG`.
  - `test_beat_detector_ignores_floating_noise_and_detects_beats`: feeds 10 blocks of low-amplitude noise (`2048 ± 12`) -> asserts `beat == false && musicActive == false`; then feeds rhythmic high-amplitude blocks (`2048 ± 450` alternating with `2048 ± 60`) -> asserts `beat == true` and `musicActive == true`.
  - `test_simulator_override_expires_and_handles_rollover`: triggers brake at `nowMs = 0xFFFFFF00u` for `500ms`; asserts active at `0xFFFFFFF0u` (`snap.lonG <= -0.7f && snap.simActive == true`) and expired at `0x00000200u` (`snap.simActive == false`).

- [ ] **Step 2: Run test to verify it fails**
  - Run: `pio test -e native -f test_imu_and_beat`
  - Expected: FAIL (missing headers).

- [ ] **Step 3: Implement `ImuFilter`, `BeatDetector`, and `SimulatorOverride`**
  - `ImuFilter`: stores calibrated resting gravity vector `(bx, by, bz)`, subtracts resting gravity (`dx = rawX - bx`, etc.), projects/rotates into horizontal longitudinal/lateral axes (or orthonormal frame aligned with gravity) so tilted dash mounts cancel gravity cleanly, applies axis flips and exponential low-pass filter.
  - `BeatDetector`: computes block mean (DC offset), peak-to-peak span, and RMS; gates out blocks where `peakToPeak < 45` (unconnected/quiet noise floor); updates rolling average energy and declares `beat = true` when `rms > rollingAvg * threshold(sensitivity)` with 220 ms refractory window, keeping `musicActive = true` for 2500 ms after recent beats.
  - `SimulatorOverride`: uses unsigned elapsed math `(uint32_t)(nowMs - startMs) < durationMs` so `millis()` rollover never stalls overrides.

- [ ] **Step 4: Run test to verify pass and commit**
  - Run: `pio test -e native -f test_imu_and_beat`
  - Expected: 4 tests PASS.
  - Commit: `git add include/ImuFilter.h src/ImuFilter.cpp include/BeatDetector.h src/BeatDetector.cpp include/SimulatorOverride.h src/SimulatorOverride.cpp test/test_imu_and_beat/ && git commit -m "feat: add IMU tilt filter, mic beat detector, and simulator overrides"`

---

### Task 3: PersonalityEngine & BuzzerSequencer

**Files:**
- Create: `include/PersonalityEngine.h`, `src/PersonalityEngine.cpp`, `include/BuzzerSequencer.h`, `src/BuzzerSequencer.cpp`
- Test: `test/test_personality/test_main.cpp`, `test/test_buzzer_and_sim/test_main.cpp`

**Interfaces:**
- Consumes: `DottieConfig`, `SensorSnapshot` from Task 1
- Produces:
  - `enum class ReactionState : uint8_t { Idle, Sleepy, HighSpeed, Dancing, HardCornerLeft, HardCornerRight, HardAccel, HardBrake };`
  - `enum class IdleMood : uint8_t { Happy, Chill, Curious, Mischievous, Sleepy };`
  - `enum class SoundEvent : uint8_t { None, Boot, HardBrake, HardAccel, ModeClick, CalibrateOk };`
  - `struct FacePose { float eyeOffsetX; float eyeOffsetY; float eyeScaleX; float eyeScaleY; float lidTop; float lidBottom; float lidTilt; float bounceY; float hudIntensity; bool blinking; };`
  - `struct PersonalityOutput { ReactionState state; IdleMood mood; FacePose pose; SoundEvent sound; };`
  - `class PersonalityEngine`: `PersonalityOutput update(const SensorSnapshot& snap, const DottieConfig& cfg, uint32_t nowMs);`
  - `class BuzzerSequencer`: `void enqueue(SoundEvent ev);`, `uint16_t tick(uint32_t nowMs, bool muted);`, `bool isBusy() const;`

- [ ] **Step 1: Write failing tests in `test/test_personality/test_main.cpp` and `test/test_buzzer_and_sim/test_main.cpp`**
  - `test_priority_brake_overrides_dance_and_holds_without_flicker`: starts in `Dancing`, injects `lonG = -0.7f` -> asserts `state == ReactionState::HardBrake` and `sound == SoundEvent::HardBrake`; drops `lonG = 0.0f` 200 ms later -> asserts state holds `HardBrake` during hold window (≥800 ms) before returning, preventing jitter flicker.
  - `test_cornering_leans_eyes_proportionally`: feeds `latG = +0.6f` -> asserts `HardCornerRight` and `pose.eyeOffsetX > 0.0f`; feeds `latG = -0.6f` -> asserts `HardCornerLeft` and `pose.eyeOffsetX < 0.0f`.
  - `test_high_speed_and_prolonged_idle_sleepy`: feeds `gpsFix=true, speedKmh=110.0f` -> asserts `ReactionState::HighSpeed`; feeds `gpsFix=true, speedKmh=0.0f` for >120 s -> asserts `ReactionState::Sleepy`.
  - `test_buzzer_sequencer_plays_notes_and_respects_mute`: enqueues `SoundEvent::Boot`, ticks through timestamps verifying non-zero frequencies then `0` on completion; repeats with `muted = true` asserting always `0`.

- [ ] **Step 2: Run tests to verify failure**
  - Run: `pio test -e native -f test_personality` and `pio test -e native -f test_buzzer_and_sim`
  - Expected: FAIL (missing headers).

- [ ] **Step 3: Implement `PersonalityEngine` and `BuzzerSequencer`**
  - `PersonalityEngine`: enforces strict priority (`HardBrake > HardAccel > HardCorner > Dancing > HighSpeed > Sleepy > Idle`), uses unsigned elapsed timers for reaction hold (900 ms min hold for high-G reactions), cooldown (1500 ms before re-chirping same reaction), blink cycle (~3–6 s), idle glance offset, and 30-minute mood rotation; smoothly eases `FacePose` each tick using `dt`.
  - `BuzzerSequencer`: fixed 16-slot circular buffer of `{uint16_t freqHz; uint16_t durationMs;}` notes, non-blocking `tick(nowMs, muted)`.

- [ ] **Step 4: Run tests to verify pass and commit**
  - Run: `pio test -e native`
  - Expected: All native tests PASS.
  - Commit: `git add include/PersonalityEngine.h src/PersonalityEngine.cpp include/BuzzerSequencer.h src/BuzzerSequencer.cpp test/ && git commit -m "feat: add PersonalityEngine state machine and non-blocking BuzzerSequencer"`

---

### Task 4: ESP32 DisplayManager, PixelIcons & Smooth-Arc Gauge Renderer

**Files:**
- Create: `include/PixelIcons.h`, `include/DisplayManager.h`, `src/DisplayManager.cpp`, `include/Renderer.h`, `src/Renderer.cpp`

**Interfaces:**
- Consumes: `Pins`, `DottieConfig`, `SensorSnapshot`, `PersonalityOutput` from Tasks 1 & 3
- Produces:
  - `class DisplayManager`: `bool begin(uint8_t rotation, uint8_t brightness);`, `TFT_eSprite& canvas();`, `void pushFrame();`, `void setBrightness(uint8_t level);`, `void setRotation(uint8_t rotation);`
  - `class Renderer`: `void drawBootSplash(TFT_eSprite& spr, float progress, ThemeId theme);`, `void renderFrame(TFT_eSprite& spr, const PersonalityOutput& p, const SensorSnapshot& snap, const DottieConfig& cfg, bool isNight, uint32_t nowMs);`

- [ ] **Step 1: Create `include/PixelIcons.h` and `DisplayManager`**
  - `PixelIcons.h`: compact 1-bit `PROGMEM` bitmaps (16×16 / 24×24) for music note, flame/boost, Zzz, sweat drop, and GPS satellite indicator, plus helper `drawIcon1Bit(TFT_eSprite&, int16_t x, int16_t y, const uint8_t* bmp, uint8_t w, uint8_t h, uint16_t color)`.
  - `DisplayManager`: initializes `TFT_eSPI`, calls `sprite.setColorDepth(8)` and `sprite.createSprite(240, 240)` (verifying non-null allocation), configures LEDC PWM channel on `Pins::TFT_BLK` (`GPIO 32`, 5 kHz, 8-bit) for brightness control.

- [ ] **Step 2: Implement `Renderer` with Companion Mode & Speedometer Gauge Mode**
  - Color palette map for all 5 `ThemeId`s (`CyberCyan`, `JdmRed`, `SakuraPink`, `MatrixGreen`, `Amber`) using clean RGB565 colors that quantize cleanly in 8-bit sprite mode.
  - `drawBootSplash()`: crisp outer smooth arc sweep + "DOTTIE" label + opening cute eyes.
  - **Companion Mode (Default):**
    - LVGL-inspired smooth outer radial HUD ring (`spr.drawSmoothArc(120, 120, 118, 110, ...)`) visualizing live G-force direction/intensity (red top arc for brake, accent bottom/full boost arc for accel, left/right side arc for cornering, pulsing equalizer arc when dancing).
    - Center procedural Dottie face (rounded expressive eyes with smooth eyelid cutouts, dynamic mouth/blush/sweat/speed lines, pixel icons).
    - Subtle bottom speed pill (`42 MPH` / `68 KMH`) when moving (`gpsFix || simActive`).
  - **Speedometer Gauge Mode:**
    - Full 270° anti-aliased automotive radial speed arc (`drawSmoothArc`), graduated tick marks around the 240×240 perimeter, large crisp digital speed readout + unit, live G-force bar/pill, GPS fix indicator icon, and a mini reactive Dottie face tucked into the upper-center dial.

- [ ] **Step 3: Compile-check against `esp32dev` and commit**
  - Run: `pio run -e esp32dev` (with a minimal temporary `src/main.cpp` smoke harness if `main.cpp` is not yet present, or verify library compile cleanly).
  - Expected: Build succeeds with 0 errors.
  - Commit: `git add include/PixelIcons.h include/DisplayManager.h src/DisplayManager.cpp include/Renderer.h src/Renderer.cpp && git commit -m "feat: add 8-bit DisplayManager and smooth-arc Dottie Renderer"`

---

### Task 5: ESP32 Hardware Layer — ConfigStore, SensorHub & BuzzerAudio

**Files:**
- Create: `include/ConfigStore.h`, `src/ConfigStore.cpp`, `include/SensorHub.h`, `src/SensorHub.cpp`, `include/BuzzerAudio.h`, `src/BuzzerAudio.cpp`

**Interfaces:**
- Consumes: `Pins`, `DottieConfig`, `sanitizeConfig`, `SensorSnapshot`, `ImuFilter`, `BeatDetector`, `SimulatorOverride`, `BuzzerSequencer`
- Produces:
  - `class ConfigStore`: `bool load(DottieConfig& cfg);`, `bool save(const DottieConfig& cfg);`, `void resetDefaults(DottieConfig& cfg);`
  - `enum class ButtonAction : uint8_t { None, ShortPress, LongPress, DoublePress };`
  - `class SensorHub`: `void begin(const DottieConfig& cfg);`, `void update(const DottieConfig& cfg, uint32_t nowMs);`, `const SensorSnapshot& snapshot() const;`, `bool calibrateImuNow(DottieConfig& cfg);`, `ButtonAction pollButton(uint32_t nowMs);`, `SimulatorOverride& simulator();`
  - `class BuzzerAudio`: `void begin();`, `void play(SoundEvent ev);`, `void update(uint32_t nowMs, bool enabled);`

- [ ] **Step 1: Implement `ConfigStore`**
  - Persists all `DottieConfig` fields (including IMU calibration baseline `calBaseX/Y/Z` and optional STA Wi-Fi SSID/password) in ESP32 NVS `Preferences` namespace `"dottie"`. Always calls `sanitizeConfig(cfg)` on `load()` and `save()`.

- [ ] **Step 2: Implement `SensorHub` with graceful auto-detect**
  - **IMU (MPU6050 over I2C `GPIO 21/22`):** Probes `0x68` then `0x69` via `Wire` (with 50 ms I2C timeout). Wakes register `0x6B` (`0x00`), sets ±4g accel range (`0x1C = 0x08`). If not found, sets `imuPresent = false` and never blocks. `calibrateImuNow()` averages 20 samples and writes resting vector into `ImuFilter` + `cfg`.
  - **Mic (ADC1 `GPIO 34`):** Configures 12-bit attenuation (`ADC_11db`); captures 64 samples in ~4 ms every 25 ms into `BeatDetector::processBlock()`.
  - **GPS (UART2 `GPIO 16/17`, 9600 baud):** Feeds available bytes non-blocking into `TinyGPSPlus`; marks `gpsPresent = true` once valid NMEA sentences arrive; updates `speedKmh`, `gpsFix`, `gpsSats`, UTC date/time, and lat/lon.
  - **Mode Button (`GPIO 14`, `INPUT_PULLUP`):** Debounced state machine returning `ShortPress` (cycle Companion/Speedo), `LongPress` (≥1200 ms: toggle Day/Night), `DoublePress` (toggle buzzer mute).
  - Applies `SimulatorOverride::apply(snapshot, nowMs)` at the end of every `update()`.

- [ ] **Step 3: Implement `BuzzerAudio`**
  - Configures ESP32 LEDC PWM on `Pins::BUZZER_PWM` (`GPIO 25`), ticks `BuzzerSequencer`, writes `ledcWriteTone()` when frequency changes (0 = silent).

- [ ] **Step 4: Compile-check against `esp32dev` and commit**
  - Run: `pio run -e esp32dev`
  - Expected: Build succeeds with 0 errors.
  - Commit: `git add include/ConfigStore.h src/ConfigStore.cpp include/SensorHub.h src/SensorHub.cpp include/BuzzerAudio.h src/BuzzerAudio.cpp && git commit -m "feat: add NVS ConfigStore, auto-detect SensorHub, and LEDC BuzzerAudio"`

---

### Task 6: WebPortal, Mobile Web UI, Wi-Fi OTA, Main Loop & Documentation

**Files:**
- Create: `include/WebUiHtml.h`, `include/WebPortal.h`, `src/WebPortal.cpp`, `src/main.cpp`, `README.md`

**Interfaces:**
- Consumes: `DottieConfig`, `ConfigStore`, `DisplayManager`, `Renderer`, `SensorHub`, `PersonalityEngine`, `BuzzerAudio`, `SolarCalc`
- Produces:
  - `class WebPortal`: `void begin(DottieConfig& cfg, ConfigStore& store, SensorHub& sensors, BuzzerAudio& buzzer);`, `void handleClient();`, `void setRuntimeState(const PersonalityOutput& p, bool isNight, uint32_t fps);`

- [ ] **Step 1: Create embedded mobile Web UI in `include/WebUiHtml.h`**
  - Single-page dark-mode mobile HTML/CSS/JS stored in `PROGMEM` (zero external fonts/CDNs — works 100% offline on AP `Dottie`):
    - **Live Dashboard:** Dottie status header, Companion / Speedometer toggle, Day / Night toggle, live G-force / speed / mic bars, sensor presence badges (IMU / Mic / GPS).
    - **Desk Simulator:** One-tap buttons (*Hard Brake*, *Hard Accel*, *Left Turn*, *Right Turn*, *Music Dance*, *Clear*) + *Speed* slider (`0–120 MPH`).
    - **Firmware Update (OTA):** `.bin` file picker + upload button with progress bar + optional remote update URL check button (shows clear hint if STA/hotspot Wi-Fi isn't connected).
    - **Settings:** IMU thresholds, **Zero / Calibrate Now** button, axis flip checkboxes, Mic sensitivity & dance toggle, GPS unit (MPH/KMH) & highway threshold, Buzzer mute, Day & Night brightness sliders, Night Dimming mode (Manual / Auto-GPS Sunset), Color Theme selector, Screen Rotation (`0/90/180/270`), and optional STA Wi-Fi SSID/password.

- [ ] **Step 2: Implement `WebPortal` (`include/WebPortal.h`, `src/WebPortal.cpp`)**
  - Starts Wi-Fi AP (`cfg.apSsid` default `"Dottie"`, optional password, `192.168.4.1`) and if `cfg.staSsid` is non-empty, enables `WIFI_AP_STA` and connects non-blocking in background. Starts `MDNS.begin("dottie")`.
  - Endpoints:
    - `GET /` -> serves `WebUiHtml.h`
    - `GET /api/status` -> JSON with mood, reaction state, mode, isNight, fps, live G-force/speed/mic, sensor presence flags, STA IP/connected status, free heap
    - `GET /api/config` & `POST /api/config` -> reads/updates `DottieConfig`, calls `sanitizeConfig()`, saves to `ConfigStore`
    - `POST /api/calibrate` -> invokes `sensors.calibrateImuNow(cfg)` and saves
    - `POST /api/simulate` -> invokes `sensors.simulator().trigger*()` / `setSpeedKmh()` / `clear()`
    - `POST /api/ota` -> streaming upload via `Update.begin(UPDATE_SIZE_UNKNOWN)`; validates first byte `== 0xE9` (ESP32 app image magic) before writing, returns JSON ok/error, and schedules clean `ESP.restart()` on success.
    - `POST /api/ota/check` -> if STA connected and update manifest URL configured, performs HTTP check and returns latest version info (returns helpful JSON status if offline/AP-only).

- [ ] **Step 3: Implement `src/main.cpp` and `README.md`**
  - `src/main.cpp`:
    - Loads `DottieConfig` via `ConfigStore`, starts `DisplayManager`, `BuzzerAudio`, plays 1.2 s animated "Dottie" boot splash + `SoundEvent::Boot`, starts `SensorHub` and `WebPortal`.
    - Main loop: polls `WebPortal::handleClient()`, updates `SensorHub`, handles `ButtonAction` (`ShortPress` toggles Companion/Speedo + saves + clicks buzzer; `LongPress` toggles manual Night override; `DoublePress` toggles buzzer mute), resolves `isNight` (manual override OR `SolarCalc::isNightUtc()` when `dimMode == AutoGps`), updates `DisplayManager` brightness/rotation on changes, runs `PersonalityEngine::update()`, forwards `SoundEvent` to `BuzzerAudio`, and renders at ~50 FPS via `Renderer::renderFrame()` + `DisplayManager::pushFrame()`.
  - `README.md`: Owned vs. add-on BOM table, exact ESP-WROOM-32 ↔ GC9A01 + sensor wiring table, 52mm fitment notes, PlatformIO USB build/flash commands, and phone Wi-Fi OTA instructions.

- [ ] **Step 4: Full Verification & Final Commit**
  - Run all unit tests: `pio test -e native` -> Expected: all tests PASS.
  - Build full ESP32 firmware: `pio run -e esp32dev` -> Expected: exit code 0, Flash usage well below 1,966,080 bytes (`min_spiffs.csv` OTA slot), static RAM usage leaving comfortable heap for Wi-Fi + 57.6 KB sprite.
  - Commit: `git add include/WebUiHtml.h include/WebPortal.h src/WebPortal.cpp src/main.cpp README.md && git commit -m "feat: add Dottie WebPortal, OTA updater, main loop, and wiring docs"`
