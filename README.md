# Dottie — 52mm Round Car Companion Bot & Gauge

Dottie is a plug-and-play automotive companion gauge supporting **either** an **ESP-WROOM-32 (1.28" GC9A01)** **or** a **Waveshare ESP32-S3-LCD-1.85 (1.85" ST77916)** — you only need **one** of the two boards. She reacts to real-time braking, acceleration, cornering, music beats, car chimes, and GPS speed with expressive animated faces, a digital speedometer mode, day/night auto-dimming, auto screen-off, sound effects, and an offline-capable mobile Web UI with Wi-Fi OTA updates.

> **Plug-and-Play Startup:** Dottie boots and runs smoothly at 60 FPS with **only** your chosen ESP32 + display. Missing IMU, microphone, GPS, SD card, or button hardware is detected automatically without hanging or crashing.

<p align="center">
  <img src="docs/images/dottie_v1_front.jpg" alt="Dottie v1 Front — Cyber Mika on 1.28-inch Round Display" width="31%" />
  <img src="docs/images/dottie_v1_side.jpg" alt="Dottie v1 Side Profile — 52mm Gauge Shell" width="31%" />
  <img src="docs/images/dottie_v1_rear.jpg" alt="Dottie v1 Rear Cap — Flush M3 Screws, Acoustic Vents & USB-C" width="31%" />
</p>

---

## Key Features
- **4 Face Styles:**
  - **Buddy (Default):** Minimalist glowing pill eyes + reactive status/equalizer bar (`olli-ai/BuddyFace` style)
  - **Classic:** Expressive procedural eyes, blush, and reactive mouths
  - **Anime:** Glossy starry sparkle eyes, winged lashes, and animated expressions
  - **Custom GIF / 14 GitHub Face Packs:** Upload individual `.gif` files or download any of **14 built-in packs** (10 procedural 10-slot packs + 4 illustrated chibi anime 12-slot packs: `chibi-dottie`, `cyber-mika`, `kitsune-yuzu`, `neko-sora`) directly from [`packs/`](packs/README.md) (`idle`, `happy`, `brake`, `accel`, `corner`, `dance`, `dance2`, `dance3`, `scared`, `surprised`, `chime`, `sleepy`), with greyed-out installed status and automatic per-pack **Update** detection
- **Custom Color Themes:** 5 presets (*Cyber Cyan*, *JDM Red*, *Sakura Pink*, *Matrix Green*, *Amber*) + **Custom Colors** (Accent & Eyes pickers)
- **Car Chime Detection:** Lightweight Goertzel narrowband tone + cadence detector (`750–3500 Hz`) with **Auto (Any Car)** mode and a 4-second **Learn Chime** button. Distinguishes **`Chime (Parked)`** (curious door/key alert) vs. **`Chime (Alert)`** (`>= 5 MPH` amber dash warning)
- **Auto Screen-Off:** Turns off backlight & screen after 5 minutes of zero gyro/GPS motion (configurable `Off` / `2–30 min`) for always-on car USB ports; wakes on motion, speed, music, car chime, button, or Web UI
- **Hardware Detection & Desk Simulator:** Live tab shows auto-detected Board, IMU, Mic, GPS, and Storage; Simulate tab lets you test `Hard Brake`, `Hard Accel`, `Left/Right Turn`, `Music Dance` (3 styles + Random), `Car Chime`, `Scared`, `Surprised`, `Bored`, `Tired`, and target speed
- **One-Tap GitHub Releases OTA + Local `.bin` OTA:** Check & flash tagged releases directly from `ETPN/Dottie`, or upload `.bin` files offline from your phone

---

## Supported Hardware (Choose One)

You only need **ONE** of the two hardware setups below:

### Option A — DIY 1.28" Build (`esp32dev`)
- **Core:** ESP-WROOM-32 (4 MB Flash, `partitions.csv`) + 1.28" 240×240 GC9A01 Round SPI LCD (`TFT_eSPI` 8-bit sprite, `57.6 KB`)
- **Optional Add-Ons (auto-detected):** MPU6050 IMU, INMP441 I2S Mic (or MAX4466/9814 analog fallback), ATGM336H (or NEO-6M/M8N) GPS, Passive Buzzer, Push Button, SPI MicroSD (WWZMDiB)

### Option B — All-in-One 1.85" Build (`esp32s3_185`)
- **Core:** Waveshare ESP32-S3-LCD-1.85 Without Touch (16 MB Flash, 8 MB OPI PSRAM, 360×360 `ST77916` QSPI) — see [1.85" Hardware & Pin Reference](docs/porting-1.85-esp32-s3.md)
- **Built-In:** `QMI8658` IMU, `SD_MMC` microSD slot, V1/V2 audio codec + 20×30 mm 8Ω 2W speaker + mic, `GPIO 0` BOOT button
- **Optional Add-On:** UART GPS (`TX→GPIO 44`, `RX→GPIO 43`, `3.3V`, `GND`)

---

## Parts List (BOM)

### Option A — DIY 1.28" Build (`esp32dev`)
| Part | Qty | Required? | Notes |
| :--- | :---: | :---: | :--- |
| **ESP-WROOM-32 Dev Board** (30-pin or 38-pin, 4 MB Flash) | 1 | **Required** | Dual-core 240 MHz + 2.4 GHz Wi-Fi; fits inside `dottie_128_body` (optional `dottie_128_pcb_sled`) |
| **1.28" Round 240×240 GC9A01 IPS TFT LCD** (4-wire SPI, 7-pin) | 1 | **Required** | e.g., Teyleten Robot (`38.0 × 45.5 mm` round PCB + 7-pin tab) |
| **GY-521 MPU6050** 6-Axis IMU (I2C, 3.3V) | 1 | Optional | Braking, accel, cornering, scared & auto-wake reactions |
| **INMP441** I2S MEMS Mic *(recommended; MAX4466/9814 analog fallback also supported)* | 1 | Optional | Music Dance mode & Car Chime detection |
| **WWZMDiB 6-Pin SPI MicroSD TF Card Reader** (5V-regulated w/ level shifter) | 1 | Optional | Extra storage for all 14 GIF face packs |
| **FAT32 MicroSD Card** (≤ 32 GB) | 1 | Optional | Used with the MicroSD reader |
| **ATGM336H** GPS+BDS Module w/ Slim Bar Antenna *(recommended; NEO-6M/M8N also supported)* | 1 | Optional | 9600 baud, 3.3V — tiny `12×16 mm` PCB + slim antenna fit inside the 52 mm shell; powers Speedometer, High-Speed eyes & Auto-Sunset |
| **12 mm Passive Piezo Buzzer** (*passive*, not active) | 1 | Optional | Startup jingles, chimes & alert tones |
| **3×6×5 mm 2-Pin DIP Micro Tactile Push Button** | 1 | Optional | Mode / Night / Mute / Wake button — press-fits into the `6.3×3.8 mm` rear cap socket |

### Option B — All-in-One 1.85" Build (`esp32s3_185`)
| Part | Qty | Required? | Notes |
| :--- | :---: | :---: | :--- |
| **Waveshare ESP32-S3-LCD-1.85 (Without Touch)** | 1 | **Required** | 360×360 `ST77916` QSPI LCD, 16 MB Flash, 8 MB OPI PSRAM, built-in `QMI8658` IMU, `SD_MMC` slot, V1/V2 audio codec + mic, `GPIO 0` button, included `20×30 mm` 8Ω 2W speaker & JST cables |
| **FAT32 MicroSD Card** (≤ 32 GB) | 1 | Optional | Drops straight into the built-in `SD_MMC` slot |
| **ATGM336H** GPS+BDS Module w/ Slim Bar Antenna *(recommended; NEO-6M/M8N also supported)* | 1 | Optional | 9600 baud, 3.3V — connects to Waveshare UART header (`TX→GPIO 44`, `RX→GPIO 43`; leave `PPS` unconnected) |

### Shared Power, Wiring & Mounting (Both Builds)
| Item | Notes |
| :--- | :--- |
| **USB Data Cable** (Micro-USB or USB-C matching your board) | Must be **data-capable** for initial USB flash; right-angle plug recommended for dash install |
| **Car 12V → 5V USB Power Adapter** (or 12V-to-5V buck converter) | Auto Screen-Off safely handles always-on cigarette lighter / USB ports |
| **Female-to-Female Dupont Jumper Wires** (10 cm ideal) or 26–28 AWG silicone wire | Connects display & optional sensors inside the 1.28" shell |
| **3D-Printed Gauge Shell** ([`enclosure/stl/`](enclosure/stl/)) | Print in **ASA** or **ABS** (or **PETG** for shaded dash; avoid PLA in hot cars) |
| **3M VHB Automotive Double-Sided Tape** + thin foam/Kapton tape | Mounts the dash stand and secures sensors inside the 1.28" barrel (or onto the optional sled) |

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
| **GPS (UART2)** | `TX` / `RX` | `GPIO 16` / `GPIO 17` | 9600 baud, 3.3V (leave `PPS` unconnected on ATGM336H) |
| **I2S Mic (INMP441)** | `VDD` / `GND` & `L/R` | `3.3V` / `GND` | Tie `L/R` to `GND` for Left channel |
| | `SD` / `SCK` / `WS` | `GPIO 35` / `15` / `2` | 16 kHz I2S digital MEMS (`I2S_NUM_0`) |
| **Analog Mic (Fallback)** | `OUT` | `GPIO 34` | `ADC1` input-only (used if no I2S mic) |
| **Passive Buzzer** | `+` / `-` | `GPIO 25` / `GND` | LEDC PWM ch 2 |
| **Mode Button** | Pin 1 / Pin 2 | `GPIO 14` / `GND` | Internal `INPUT_PULLUP` |
| **MicroSD (HSPI)** | `VCC` / `GND` | `5V (VIN)` / `GND` | Use `5V` on 5V-regulated modules (WWZMDiB) |
| | `CS` / `SCK` / `MOSI` / `MISO` | `4` / `33` / `13` / `19` | Dedicated HSPI (isolated from GC9A01 VSPI) |

> **Breadboard Tip:** `GPIO 34` has no internal pull-down resistor. If you are testing `esp32dev` without a microphone attached, tie `GPIO 34` to `GND` to prevent floating-pin noise.

---

## Build, Test & USB Flash (PlatformIO)

```powershell
# Run Host Unit Tests (48 tests)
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
2. **Tabs:** **`Live | Simulate | GIFs | OTA | Settings`**.
3. **Internet Wi-Fi (Optional — Downloads & OTA):** To download GitHub Face Packs or GitHub Releases OTA updates, open **Settings → Internet Wi-Fi** and enter your **home 2.4 GHz Wi-Fi** or **phone Personal Hotspot** name (SSID) and password, then tap **Save Wi-Fi & Security**. *(ESP32 requires 2.4 GHz — on iPhone, enable **Maximize Compatibility** in Personal Hotspot. Dottie's own `Dottie` Wi-Fi stays active at the same time.)*

---

## 3D-Printable Gauge Enclosures

Ready-to-slice binary `.stl` files and parametric OpenSCAD sources are in [`enclosure/`](enclosure/README.md) — **flush 4× M3 screw-secured rear caps** + **snap-in C-clip stand**. Print the shell for your chosen board (Option A **or** Option B) plus the shared stand:
- **Option A — 1.28" ESP32 Deep 52 mm Gauge (`dottie_128_*`):** Houses the GC9A01 display, ESP-WROOM-32, and optional sensors (GY-521 MPU6050, INMP441 mic, etc.) with a USB-C + acoustic-vent rear cap. *Note: `dottie_128_pcb_sled.stl` is **optional** — it works cleanly for ESP32 + screen only (or tightly optimized wiring), while skipping the sled is recommended for full DuPont-jumper builds with extra sensors.*
- **Option B — 1.85" Waveshare S3 Compact 52 mm Gauge (`dottie_185_*`):** Stepped 52 mm housing for the all-in-one 1.85" board, rear 20×30 mm 8Ω 2W speaker, and flush M3 rear cap (also supports `60mm` JDM pod mode in OpenSCAD).
- **Shared Dash Stand (`dottie_dash_stand.stl`):** Snap-in C-clip 52 mm pedestal with 12° driver tilt (or slip either barrel into a standard 52 mm in-dash pod).

---

## Repository Structure

```text
├── src/ & include/        # Firmware source (core logic, renderers, board adapters, Web UI)
├── test/                  # 48 host Unity unit tests (pio test -e native)
├── packs/                 # 14 downloadable animated GIF packs (10 procedural 10-slot + 4 anime 12-slot)
├── certs/ & scripts/      # Trusted root CA PEMs, binary CA bundle & Web UI gzip builders
├── enclosure/             # 52mm OpenSCAD sources, watertight STLs & print guide
├── docs/                  # Waveshare 1.85" ESP32-S3 hardware & architecture reference
└── .github/workflows/     # CI (native tests, packs, STLs, builds) & tagged OTA releases
```

---

## Contributors

- **ETPN** — Project Creator, Hardware Design & Testing
- **Antigravity** — AI Co-Author (Firmware, Web Portal, 3D Enclosures, GIF Packs & Unit Tests)
