# Dottie — 52mm Round AI Car Companion & Gauge

Dottie is a plug-and-play **ESP-WROOM-32** + **1.28" 240×240 round GC9A01** automotive companion gauge. It reacts to real-time braking, acceleration, cornering, music beats, and GPS speed with expressive animated eyes, a digital speedometer mode, day/night auto-dimming, buzzer chimes, and an offline-capable mobile Web UI with Wi-Fi OTA updates.

> **Plug-and-Play Startup:** Dottie boots and runs smoothly at ~50 FPS with **only** the ESP32 + GC9A01 display wired. Missing IMU, microphone, GPS, or button hardware is detected automatically without hanging or crashing.

---

## Bill of Materials (Owned vs. Add-On)

| Status | Component | Notes |
|---|---|---|
| **Owned (Core)** | ESP-WROOM-32 DevKit (`esp32dev`) | 4 MB Flash, ~520 KB SRAM, no PSRAM |
| **Owned (Core)** | 1.28" 240×240 Round TFT (`GC9A01`, SPI) | 8-bit `TFT_eSprite` framebuffer (`57.6 KB`) |
| **Optional Add-On** | MPU6050 (GY-521) 3-axis IMU | Enables live G-force reactions (brake/accel/corner) |
| **Optional Add-On** | MAX4466 or MAX9814 Analog Mic | Enables music beat-sync dance mode (`ADC1` only) |
| **Optional Add-On** | NEO-6M / NEO-M8N UART GPS | Enables live Speedometer + Auto-GPS sunset dimming |
| **Optional Add-On** | Passive Piezo Buzzer | Enables boot, G-force, and mode-switch chimes |
| **Optional Add-On** | Momentary Push Button | Short: Mode, Long: Day/Night, Double: Mute |
| **Optional Add-On** | SPI MicroSD Module (e.g. WWZMDiB) | Auto-detected on boot (FAT32); falls back to LittleFS |
| **Power (In-Car)** | 12V → 5V USB Buck Converter (≥ 2A) | Powers ESP32 via USB or `5V/VIN` pin |

---

## Wiring Table (`ESP-WROOM-32`)

| Module | Module Pin | ESP32 GPIO | Notes |
|---|---|---|---|
| **GC9A01 Display** | `VCC` / `GND` | `3.3V` / `GND` | 4-wire VSPI @ 40 MHz |
| | `SCL` (`SCK`) | `GPIO 18` | VSPI Clock |
| | `SDA` (`MOSI`) | `GPIO 23` | VSPI MOSI |
| | `CS` | `GPIO 5` | Chip Select |
| | `DC` | `GPIO 27` | Data / Command |
| | `RST` | `GPIO 26` | Reset |
| | `BLK` | `GPIO 32` | Backlight PWM (LEDC ch 0) |
| **MPU6050 IMU** | `VCC` / `GND` | `3.3V` / `GND` | I2C (`0x68` or `0x69`) |
| | `SDA` | `GPIO 21` | I2C Data |
| | `SCL` | `GPIO 22` | I2C Clock |
| **GPS (UART2)** | `TX` | `GPIO 16` | ESP32 `RX2` (9600 baud) |
| | `RX` | `GPIO 17` | ESP32 `TX2` |
| **Analog Mic** | `OUT` | `GPIO 34` | `ADC1` input-only (Wi-Fi safe) |
| **Passive Buzzer** | `+` / `-` | `GPIO 25` / `GND` | LEDC PWM ch 2 |
| **Mode Button** | Pin 1 / Pin 2 | `GPIO 14` / `GND` | Internal `INPUT_PULLUP` |
| **MicroSD (HSPI)** | `VCC` / `GND` | `5V (VIN)` / `GND` | Use `5V` on 5V-regulated modules (WWZMDiB) |
| | `CS` | `GPIO 4` | Dedicated HSPI (isolated from GC9A01 VSPI) |
| | `SCK` | `GPIO 33` | HSPI Clock |
| | `MOSI` | `GPIO 13` | HSPI MOSI |
| | `MISO` | `GPIO 19` | HSPI MISO |

---

## 52mm Automotive Gauge Fitment Notes

- A standard **1.28" GC9A01** module has a ~32.4 mm active diameter on a ~36–38 mm circular PCB, which fits cleanly inside a **52 mm (2-1/16")** automotive gauge pod or 3D-printed bezel with a smoked or clear acrylic lens.
- Mount the **MPU6050** rigidly inside the pod or dash (tilt angle does not matter — use **Zero / Calibrate IMU Now** in the Web UI after mounting, and toggle **Flip Longitudinal / Lateral Axis** if mounted facing backward or sideways).
- Route the **GPS antenna** near the windshield/dash top for a quick cold-start fix.

---

## Build, Test & USB Flash (PlatformIO)

### Run Native Unit Tests (Host PC)
```powershell
python -m platformio test -e native
```

### Build & Flash Over USB

**1.28" ESP-WROOM-32 (`esp32dev`, `partitions.csv` dual-OTA + 1.125 MB LittleFS):**
```powershell
python -m platformio run -e esp32dev -t upload
```

**1.85" Waveshare ESP32-S3 (`esp32s3_185`, 360×360 ST77916, auto-detects V1 PCM5101 vs V2 ES8311):**
```powershell
python -m platformio run -e esp32s3_185 -t upload
```
*(For the 1.85" Waveshare board, only connect an optional UART GPS to the 4-pin header `TX→GPIO 44`, `RX→GPIO 43`, `3.3V`, `GND`; IMU, speaker, mic, and microSD are all built in, and `GPIO 0` BOOT acts as the Mode Button.)*

---

## Phone Wi-Fi Control & OTA Updates

1. Power on Dottie. Within 2 seconds, Dottie creates a Wi-Fi Access Point named **`Dottie`** (open by default).
2. Connect your phone to **`Dottie`** and open **`http://192.168.4.1`** (or **`http://dottie.local`**).
3. Use the mobile dashboard to:
   - Toggle **Companion / Speedometer** mode, **Day / Night** theme, and **Face Style** (*Classic* / *Anime* / *Custom GIF*).
   - Upload custom animated anime GIFs (auto-detected FAT32 microSD card if inserted, or ~1.1 MB onboard LittleFS otherwise) across 6 slots (`idle`, `happy`, `brake`, `accel`, `corner`, `dance`) via the **GIFs** tab or by copying `.gif` files to `/gifs/` on the SD card from a PC.
   - Test reactions at your desk via the **Simulate** tab (*Hard Brake*, *Hard Accel*, *Left/Right Turn*, *Music Dance*, *Speed* slider).
   - Calibrate the IMU, tune G-force thresholds, pick color themes, and adjust screen rotation (`0°/90°/180°/270°`).
4. **Wireless OTA Update:**
   - Build the firmware (`python -m platformio run -e esp32dev`), locate `.pio/build/esp32dev/firmware.bin`, open the **OTA** tab in the Web UI, select `firmware.bin`, and tap **Upload**. Dottie validates the ESP32 image header (`0xE9`), flashes the inactive OTA slot, and reboots automatically.

---

## Upgrading to a 1.85" Round ESP32-S3 (360×360)

See [docs/porting-1.85-esp32-s3.md](docs/porting-1.85-esp32-s3.md) for the architecture breakdown and the 4 thin hardware adapter swaps needed to run Dottie on a Waveshare 1.85" ESP32-S3 board.
