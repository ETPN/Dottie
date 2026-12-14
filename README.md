# Dottie — 52mm Round Car Companion Bot & Gauge

Dottie is a plug-and-play automotive companion gauge supporting **either** an **ESP-WROOM-32 (1.28" GC9A01)** **or** a **Waveshare ESP32-S3-LCD-1.85 (1.85" ST77916)** — you only need **one** of the two boards. She reacts to real-time braking, acceleration, cornering, music beats, car chimes, and GPS speed with expressive animated faces, a digital speedometer mode, day/night auto-dimming, auto screen-off, sound effects, and an offline-capable mobile Web UI with Wi-Fi OTA updates.

> **Plug-and-Play Startup:** Dottie boots and runs smoothly at 60 FPS with **only** your chosen ESP32 + display. Missing IMU, microphone, GPS, SD card, or button hardware is detected automatically without hanging or crashing.

---

## Key Features
- **4 Face Styles:**
  - **Buddy (Default):** Minimalist glowing pill eyes + reactive status/equalizer bar (`olli-ai/BuddyFace` style)
  - **Classic:** Expressive procedural eyes, blush, and reactive mouths
  - **Anime:** Glossy starry sparkle eyes, winged lashes, and animated expressions
  - **Custom GIF / 10 GitHub Face Packs:** Upload individual `.gif` files or download any of **10 built-in 9-slot packs** directly from [`packs/`](packs/README.md) (`idle`, `happy`, `brake`, `accel`, `corner`, `dance`, `scared`, `surprised`, `chime`)
- **Custom Color Themes:** 5 presets (*Cyber Cyan*, *JDM Red*, *Sakura Pink*, *Matrix Green*, *Amber*) + **Custom Colors** (Accent & Eyes pickers)
- **Car Chime Detection:** Lightweight Goertzel narrowband tone + cadence detector (`750–3500 Hz`) with **Auto (Any Car)** mode and a 4-second **Learn Chime** button. Distinguishes **`Chime (Parked)`** (curious door/key alert) vs. **`Chime (Alert)`** (`>= 5 MPH` amber dash warning)
- **Auto Screen-Off:** Turns off backlight & screen after 5 minutes of zero gyro/GPS motion (configurable `Off` / `2–30 min`) for always-on car USB ports; wakes on motion, speed, button, or Web UI
- **One-Tap GitHub Releases OTA + Local `.bin` OTA:** Check & flash tagged releases directly from `ETPN/Dottie`, or upload `.bin` files offline from your phone

---

## Supported Hardware (Choose One)

You only need **ONE** of the two hardware setups below:

### Option A — DIY 1.28" Build (`esp32dev`)
- **Core:** ESP-WROOM-32 (4 MB Flash, `partitions.csv`) + 1.28" 240×240 GC9A01 Round SPI LCD (`TFT_eSPI` 8-bit sprite, `57.6 KB`)
- **Optional Add-Ons (auto-detected):** MPU6050 IMU, MAX4466/9814 Mic, NEO-6M/M8N GPS, Passive Buzzer, Push Button, SPI MicroSD (WWZMDiB)

### Option B — All-in-One 1.85" Build (`esp32s3_185`)
- **Core:** Waveshare ESP32-S3-LCD-1.85 Without Touch (16 MB Flash, 8 MB OPI PSRAM, 360×360 `ST77916` QSPI) — see [1.85" Hardware & Pin Reference](docs/porting-1.85-esp32-s3.md)
- **Built-In:** `QMI8658` IMU, `SD_MMC` microSD slot, V1/V2 audio codec + 20×30 mm 8Ω 2W speaker + mic, `GPIO 0` BOOT button
- **Optional Add-On:** UART GPS (`TX→GPIO 44`, `RX→GPIO 43`, `3.3V`, `GND`)

---

## Wiring Table (`ESP-WROOM-32` / `esp32dev`)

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
| | `SDA` / `SCL` | `GPIO 21` / `GPIO 22` | I2C Bus |
| **GPS (UART2)** | `TX` / `RX` | `GPIO 16` / `GPIO 17` | 9600 baud |
| **Analog Mic** | `OUT` | `GPIO 34` | `ADC1` input-only (Wi-Fi safe) |
| **Passive Buzzer** | `+` / `-` | `GPIO 25` / `GND` | LEDC PWM ch 2 |
| **Mode Button** | Pin 1 / Pin 2 | `GPIO 14` / `GND` | Internal `INPUT_PULLUP` |
| **MicroSD (HSPI)** | `VCC` / `GND` | `5V (VIN)` / `GND` | Use `5V` on 5V-regulated modules (WWZMDiB) |
| | `CS` / `SCK` / `MOSI` / `MISO` | `4` / `33` / `13` / `19` | Dedicated HSPI (isolated from GC9A01 VSPI) |

> **Breadboard Tip:** `GPIO 34` has no internal pull-down resistor. If you are testing `esp32dev` without a microphone attached, tie `GPIO 34` to `GND` to prevent floating-pin noise.

---

## Build, Test & USB Flash (PlatformIO)

```powershell
# Run Host Unit Tests (24 tests)
python -m platformio test -e native

# Build & Flash ONLY the environment matching your board:
# Option A: 1.28" ESP-WROOM-32
python -m platformio run -e esp32dev -t upload

# Option B: 1.85" Waveshare ESP32-S3
python -m platformio run -e esp32s3_185 -t upload
```

*(For the 1.85" Waveshare board, only connect an optional UART GPS to `TX→GPIO 44`, `RX→GPIO 43`, `3.3V`, `GND`; IMU, speaker, mic, and microSD are built in, and `GPIO 0` BOOT acts as the Mode Button.)*

---

## Physical Button Controls

| Action | Behavior |
| :--- | :--- |
| **Any Press (when asleep)** | Wakes the screen from Auto Screen-Off without changing mode or settings |
| **Short Press** | Toggles **Companion Mode ↔ Speedometer Mode** |
| **Long Press (`1.2 s`)** | Toggles **Day ↔ Night** theme |
| **Double Press** | Mutes / unmutes **Buzzer / Speaker** sound effects |

---

## Phone Wi-Fi Control (`http://192.168.4.1` / `http://dottie.local`)

1. **Offline Car Control (Dottie's Own Wi-Fi / AP):** Join the **`Dottie`** Wi-Fi network on your phone and open **`http://192.168.4.1`**. Works completely offline with no internet. Set a WPA2 **Dottie Wi-Fi Password** (8+ chars) in **Settings → Dottie's Own Wi-Fi (AP)** before leaving Dottie permanently in your car.
2. **Tabs:** **`Live | Simulate | Settings | GIFs | OTA`**.
3. **Internet Wi-Fi (Optional — Downloads & OTA):** To download GitHub Face Packs or GitHub Releases OTA updates, open **Settings → Internet Wi-Fi** and enter your **home 2.4 GHz Wi-Fi** or **phone Personal Hotspot** name (SSID) and password, then tap **Save Wi-Fi & Security**. *(ESP32 requires 2.4 GHz — on iPhone, enable **Maximize Compatibility** in Personal Hotspot. Dottie's own `Dottie` Wi-Fi stays active at the same time.)*

---

## 3D-Printable Gauge Enclosures

Ready-to-slice binary `.stl` files and parametric OpenSCAD sources are in [`enclosure/`](enclosure/README.md) — **100% tool-free assembly** (4-lug 30° bayonet twist-lock rear caps + snap-in C-clip stand). Print the shell for your chosen board (Option A **or** Option B) plus the shared stand:
- **Option A — 1.28" ESP32 Deep 52 mm Gauge (`dottie_128_*`):** Houses the GC9A01 display, an axial dual-deck PCB sled for the ESP-WROOM-32 + GY-521 MPU6050 + WWZMDiB MicroSD + MAX4466 mic + 12 mm buzzer, and bayonet rear cap.
- **Option B — 1.85" Waveshare S3 Compact 52 mm Gauge (`dottie_185_*`):** Stepped 52 mm housing for the all-in-one 1.85" board, rear 20×30 mm 8Ω 2W speaker, and bayonet rear cap (also supports `60mm` JDM pod mode in OpenSCAD).
- **Shared Dash Stand (`dottie_dash_stand.stl`):** Snap-in C-clip 52 mm pedestal with 12° driver tilt (or slip either barrel into a standard 52 mm in-dash pod).

---

## Repository Structure

```text
├── src/ & include/        # Firmware source (core logic, renderers, board adapters, Web UI)
├── test/                  # 24 host Unity unit tests (pio test -e native)
├── packs/                 # 10 downloadable 9-slot animated GIF packs + generator/verifier
├── enclosure/             # Tool-free 52mm OpenSCAD sources, watertight STLs & print guide
├── docs/                  # Waveshare 1.85" ESP32-S3 hardware & architecture reference
└── .github/workflows/     # CI (native tests, packs, STLs, builds) & tagged OTA releases
```
