# Porting Dottie to a 1.85" Round ESP32-S3 (360×360)

Dottie is structured around a clean split between **portable core logic** and **thin hardware adapters**. Upgrading from the 1.28" ESP-WROOM-32 (`240×240`) build to an all-in-one **Waveshare 1.85" Round ESP32-S3 (`360×360`)** board requires changing only the 4 hardware-facing adapters while keeping all core logic, UI, and rendering math intact.

> **Status: Implemented!** The `[env:esp32s3_185]` environment in `platformio.ini` is now built into this repository with full support for the 360×360 ST77916 QSPI display, QMI8658 IMU, SD_MMC + LittleFS, UART GPS, and automatic runtime **V1 (`PCM5101A` + MEMS mic)** vs **V2 (`ES8311` + `ES7210`)** audio detection (`python -m platformio run -e esp32s3_185 -t upload`).

## Modules That Port Unchanged

The following modules have **zero** ESP-WROOM-32 pin or 240×240 hardcoded assumptions and port without modification:

- `ConfigModel` (`include/ConfigModel.h`, `src/ConfigModel.cpp`) — configuration schema, defaults, and sanitization
- `SolarCalc` (`include/SolarCalc.h`, `src/SolarCalc.cpp`) — UTC sunrise/sunset auto-dimming calculation
- `ImuFilter` (`include/ImuFilter.h`, `src/ImuFilter.cpp`) — tilt-compensated 3-axis calibration and exponential G-force filtering
- `BeatDetector` (`include/BeatDetector.h`, `src/BeatDetector.cpp`) — normalized envelope and beat detection
- `SimulatorOverride` (`include/SimulatorOverride.h`, `src/SimulatorOverride.cpp`) — desk simulator overrides
- `PersonalityEngine` (`include/PersonalityEngine.h`, `src/PersonalityEngine.cpp`) — state machine, G-force priority, mood rotation, and pose smoothing
- `BuzzerSequencer` (`include/BuzzerSequencer.h`, `src/BuzzerSequencer.cpp`) — non-blocking tone sequence state machine
- `Renderer` (`include/Renderer.h`, `src/Renderer.cpp`) — resolution-independent vector/sprite renderer (automatically scales from `spr.width()` / `spr.height()`)
- `GifSlot` (`include/GifSlot.h`, `src/GifSlot.cpp`) — GIF reaction slot validation and mapping
- `GifPlayer` (`include/GifPlayer.h`, `src/GifPlayer.cpp`) — `AnimatedGIF` decoder (swap `LittleFS` for `SD_MMC` to store massive SD-card anime GIF packs on the 1.85" board)
- `ConfigStore` (`include/ConfigStore.h`, `src/ConfigStore.cpp`) — ESP32 NVS (`Preferences`) persistence
- `WebPortal` (`include/WebPortal.h`, `src/WebPortal.cpp`) — Wi-Fi AP/STA, mDNS, REST API, and OTA update server
- `WebUiHtml` (`include/WebUiHtml.h`) — embedded mobile web dashboard

---

## The 4 Thin Hardware Swaps

For a **Waveshare ESP32-S3-Touch-LCD-1.85** (360×360 round ST77916, 8 MB PSRAM, onboard QMI8658 IMU, I2S mic, I2S audio codec + speaker):

### 1. `DisplayManager` → ST77916 QSPI (360×360) + 16-bit PSRAM Sprite
- **Current (1.28" ESP-WROOM-32):** `TFT_eSPI` over 4-wire VSPI (`GC9A01`, 240×240) with an **8-bit** sprite (`57,600` bytes in internal SRAM) and LEDC ch 0 backlight on `GPIO 32`.
- **1.85" ESP32-S3 Swap:** Replace `TFT_eSPI` with `Arduino_GFX` (ST77916 QSPI driver) or the Waveshare BSP display driver, and allocate a **16-bit RGB565** framebuffer (`360×360×2 = 259,200` bytes) in the S3's **8 MB PSRAM** (`ps_malloc` / PSRAM-backed canvas).
- `Renderer::renderFrame()` and `Renderer::drawBootSplash()` read `spr.width()` and `spr.height()`, so scaling to `360×360` is automatic.

### 2. `SensorHub` IMU → Onboard QMI8658 I2C
- **Current:** MPU6050 / GY-521 over I2C (`SDA=21, SCL=22`).
- **1.85" ESP32-S3 Swap:** Replace `initMpu6050()` / `readRawImu()` in `SensorHub` with a QMI8658 I2C read on the Waveshare board's internal I2C bus.
- Feed the resulting `(xG, yG, zG)` readings into the exact same `ImuFilter::update()` and `ImuFilter::calibrate()`.

### 3. `SensorHub` Mic → Onboard I2S Microphone
- **Current:** Analog MAX4466 / MAX9814 on `ADC1` (`GPIO 34`).
- **1.85" ESP32-S3 Swap:** Replace `analogRead(Pins::MIC_ADC)` in `SensorHub::updateMic()` with an ESP-IDF / Arduino `I2S` DMA read from the onboard PDM/I2S microphone, computing peak-to-peak or RMS amplitude in `[0.0, 1.0]`.
- Feed that normalized sample into the exact same `BeatDetector::processBlock()`.

### 4. `BuzzerAudio` → Onboard I2S Audio Codec + Speaker (+ External GPS)
- **Current:** Passive piezo buzzer driven by LEDC PWM ch 2 on `GPIO 25`.
- **1.85" ESP32-S3 Swap:** Keep `BuzzerSequencer` unchanged, and in `BuzzerAudio::update()` synthesize a simple sine/square wave buffer at `sequencer_.tick(nowMs, !enabled)` Hz to the onboard I2S DAC/codec (`PCM5101` / `ES8311` + speaker).
- **GPS:** Wire an external UART GPS module (e.g., NEO-6M / NEO-M8N) to two free pins on the Waveshare expansion header and point `Serial2` in `SensorHub` to those pins.

---

## Suggested `platformio.ini` Addition

Add a new environment alongside `[env:esp32dev]` when targeting the S3 board:

```ini
[env:esp32s3_185]
platform = espressif32@6.9.0
board = esp32-s3-devkitc-1
framework = arduino
board_build.arduino.memory_type = qio_opi
build_flags =
  -DBOARD_HAS_PSRAM
  -DDOTTIE_BOARD_S3_185=1
```
