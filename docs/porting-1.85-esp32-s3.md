# Waveshare ESP32-S3-LCD-1.85 Hardware & Architecture Reference

Dottie natively supports the **Waveshare ESP32-S3-LCD-1.85 (Without Touch)** via `[env:esp32s3_185]` in `platformio.ini`, sharing all portable core logic with `[env:esp32dev]` through thin hardware adapters.

```powershell
python -m platformio run -e esp32s3_185 -t upload
```

---

## Hardware & Memory Layout

- **MCU & Memory:** ESP32-S3 (`240 MHz`), `16 MB` Flash (`partitions_16mb.csv`), `8 MB` OPI PSRAM (`qio_opi` + `-DBOARD_HAS_PSRAM`)
- **Display:** `360×360` round `ST77916` over `60 MHz` QSPI (`GFX Library for Arduino @ 1.4.9`), `Arduino_Canvas` 16-bit framebuffer in PSRAM
- **IMU:** Onboard `QMI8658` (`0x6B` / `0x6A`, `±4g` @ `250 Hz` ODR) on internal I2C
- **I/O Expander:** `TCA9554` (`0x20`) managing LCD reset (`EXIO1`), touch reset (`EXIO0`), and `SD_MMC` CS (`EXIO2`)
- **Storage:** Onboard microSD (`1-bit SD_MMC`) with automatic `LittleFS` fallback
- **Audio (Auto-Detected at Boot):**
  - **V1 Hardware:** `PCM5101A` I2S DAC speaker (`I2S_NUM_0` TX) + dedicated digital MEMS microphone (`I2S_NUM_1` RX)
  - **V2 Hardware:** `ES8311` DAC (`0x18`, speaker amp `GPIO 15`) + `ES7210` ADC (`0x40`/`0x41`) sharing full-duplex `I2S_NUM_0` (`MCLK = 256×Fs` on `GPIO 2`)

---

## Pin Map (`include/Pins.h`, `DOTTIE_BOARD_S3_185`)

| Subsystem | Pin / Address | GPIO | Notes |
| :--- | :--- | :--- | :--- |
| **ST77916 QSPI LCD** | `CS` / `SCK` | `21` / `40` | QSPI Clock & Chip Select |
| | `D0` / `D1` / `D2` / `D3` | `46` / `45` / `42` / `41` | Quad SPI Data |
| | `TE` / `BLK` | `18` / `5` | Tearing Effect / Backlight PWM |
| **Internal I2C Bus** | `SDA` / `SCL` | `11` / `10` | `TCA9554` (`0x20`), `QMI8658` (`0x6B`), `ES8311` (`0x18`), `ES7210` (`0x40`) |
| **Onboard MicroSD** | `CLK` / `CMD` / `D0` | `14` / `17` / `16` | `1-bit SD_MMC` |
| **Audio I2S Bus** | `BCK` / `LRCK` / `DOUT` / `DIN` | `48` / `38` / `47` / `39` | Shared V1 & V2 I2S bus |
| | `V1_MIC_WS` / `V1_MIC_SCK` | `2` / `15` | V1 MEMS Mic |
| | `V2_MCLK` / `V2_PA_CTRL` | `2` / `15` | V2 Master Clock & Speaker Amp |
| **Mode Button** | Onboard `BOOT` | `0` | `INPUT_PULLUP` |
| **Optional UART GPS** | `RX` / `TX` | `44` / `43` | Expansion UART header (`9600` baud) |

---

## Portable Core Modules (Shared Across Both Boards)

- `ConfigModel` / `ConfigStore`: Configuration schema, bounds sanitization, and ESP32 NVS persistence
- `PersonalityEngine`: State machine, G-force priority, mood rotation, blinking, and pose smoothing
- `Renderer`: Resolution-independent vector/sprite renderer (auto-scales from `240×240` to `360×360` with `DottieCanvas`)
- `ImuFilter`, `BeatDetector`, `ChimeDetector`: Tilt-compensated G-force filtering, beat detection, and `750–3500 Hz` Goertzel car chime detector
- `AutoSleepTracker`, `SolarCalc`, `BuzzerSequencer`, `SimulatorOverride`: Auto screen-off, GPS sunset dimming, sound sequencer, and desk simulator
- `GifSlot`, `GifPlayer`, `OtaManifest`, `WebPortal`: 12-slot GIF playback (including `sleepy` & 3 dance variants), GitHub Face Packs, GitHub Releases OTA, and mobile Web UI
