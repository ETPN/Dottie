# Dottie — DIY Mochi 4 Dashboard Gauge Design Document

**Date:** 2026-12-13  
**Project:** Dottie (52mm Automotive Gauge Companion)  
**Target Hardware:** ESP-WROOM-32 (ESP-32S) + 1.28" 240×240 Round GC9A01 SPI TFT  

---

## 1. Intent & Why

Build a DIY take on the **Dasai Futures Mochi 4** dashboard companion that fits in or on a car dashboard in a **standard 52mm (2-1/16") automotive gauge** form factor.

The primary goal is **personality first**: a lively, expressive digital character that reacts to how you drive and what you're listening to, upgraded beyond the original Mochi with:
- **G-force reactions** to hard braking, fast acceleration, and cornering
- **Music-reactive dancing** via an onboard microphone sensor
- **GPS-driven speed reactions** and a clean automotive speedometer mode
- **Sound effects** (chirps, alerts, little melodies) via a passive buzzer
- **Phone-friendly Wi-Fi Web UI** for configuration, calibration, and live testing

Because the builder currently owns **only the ESP-WROOM-32 and the 1.28" GC9A01 round display**, the firmware must run immediately on just those two parts—with built-in Web UI simulation controls to preview every reaction—and automatically enable each additional sensor (IMU, mic, GPS, buzzer, button) as it gets wired in.

---

## 2. Goals, Non-Goals, and Anti-Goals

### Goals
- **Expressive, fluid personality:** Smooth 30–60 FPS procedural face animations (blinking, looking around, moods, G-force reactions, beat-synced dancing).
- **Modern gauge polish:** Crisp, LVGL-inspired automotive aesthetics for the outer HUD ring, speedometer mode, and pixel/vector icons (anti-aliased smooth arcs, clean tick marks, subtle color accents).
- **Zero-friction setup:** Boot into a Wi-Fi Access Point (`Dottie`) with a mobile-friendly web UI for tuning thresholds, units (MPH/KMH), themes, buzzer mute, and mounting-angle calibration.
- **Modular plug-and-play hardware:** Missing sensors never crash or block boot; each sensor auto-detects or can be enabled/disabled and simulated from the web UI.
- **Car-ready reliability:** Runs off 5V USB / 12V-to-5V car power (no LiPo battery required on a hot dash), remembers all settings across power cycles, and calibrates to whatever angle the gauge is mounted at.

### Non-Goals
- Playing arbitrary user-uploaded video files or full-screen animated GIFs.
- OBD-II / CAN-bus vehicle integration (speed comes from GPS; motion from the IMU).
- Bluetooth audio streaming or voice recognition (mic is strictly for music rhythm/energy detection).
- Designing a custom 3D-printed STL enclosure in this phase (dimensions and mounting notes are documented for a standard 52mm pod).

### Anti-Goals (What would make this feel like a failure)
- **Choppy or flickering screen:** Tearing, visible redraw sweeps, or sub-20 FPS animations.
- **Fragile boot / sensor hang:** Freezing on boot when GPS has no satellite fix or when IMU/mic/GPS aren't plugged in yet.
- **Unusable in a moving car:** Requiring a laptop to change sensitivity, or failing to work because the gauge is tilted 20° in a dash pod without a "Zero/Calibrate" button.
- **Wi-Fi breaking the microphone:** Putting the analog mic on an ESP32 ADC2 pin (which fails whenever Wi-Fi is active).

---

## 3. Constraints

- **Owned Hardware:**
  - `ESP-WROOM-32` (ESP-32S dev board): dual-core 240 MHz, Wi-Fi/BT, 4 MB flash, ~520 KB SRAM, **no PSRAM**.
  - `Teyleten Robot 1.28" Round TFT LCD`: 240×240 RGB, `GC9A01` driver, 4-wire SPI (`VCC, GND, SCL, SDA, RES, DC, CS, BLK`).
- **RAM & Flash Budget:** Because there is no PSRAM and Wi-Fi + HTTP server consume significant heap (~100–150 KB), a full-screen 16-bit framebuffer (240×240×2 = 115 KB contiguous) is risky. Rendering must use an **8-bit color `TFT_eSprite` (240×240×1 = 57.6 KB)** or equivalent low-RAM buffered strategy so animations stay flicker-free with comfortable heap margin. Flash uses the **`min_spiffs.csv` dual-OTA partition table** (~1.9 MB per app slot on 4 MB flash) so Wi-Fi OTA updates are supported permanently without USB repartitioning.
- **Physical Fitment:** An ESP-WROOM-32 dev board is ~51–55 mm × 28 mm. Inside a 52 mm gauge housing, it fits either lengthwise in a deep gauge cup behind the 1.28" PCB, or mounted behind the dash connected via a short 7–8 wire harness.
- **Car Environment:** Powered from ignition-switched 5V USB (or 12V→5V buck converter). GPS antenna needs sky visibility (on-dash or near windshield).

---

## 4. Approaches Considered

We evaluated three software approaches for the ESP-WROOM-32 + GC9A01:

1. **Procedural Face + Compact Pixel Icons (`TFT_eSPI` + Sprites) — Base Pick:** Draws eyes, eyelids, mouths, and effects procedurally in RAM at 40–60 FPS, accented with compact bitmaps. Fits easily in 4 MB flash / 520 KB SRAM and lets expressions react continuously to real G-forces and music beats.
2. **GIF / Sprite-Sheet Player (`AnimatedGIF` + LittleFS):** Stores pre-rendered GIFs in flash and allows uploading new ones via Web UI. Rejected as primary because 4 MB flash holds very few 240×240 clips, frame rates drop to ~15–25 FPS, and reactions snap rigidly between clips instead of blending smoothly with physics.
3. **Full LVGL Gauge Framework:** Rich widget toolkit with polished automotive gauges and transitions. Rejected as primary because LVGL's RAM/boilerplate overhead is heavy for a non-PSRAM ESP32 when personality is the star.

### Selected Approach: Hybrid of #1 with #3's Gauge Polish
Build on **Approach #1 (`TFT_eSPI` + 8-bit `TFT_eSprite`)** for silky, physics-driven procedural Mochi expressions, while borrowing **Approach #3's automotive gauge polish** for the HUD and icons—specifically anti-aliased radial arcs (`drawSmoothArc`), clean graduated tick marks, smooth eased needle/bar fills, and crisp modern pixel/vector badges (music equalizer bars, turbo/flame icons, G-force arc, speed pill).

---

## 5. Hardware BOM & Pinout

### Already Owned
| Component | Notes |
|---|---|
| ESP-WROOM-32 (ESP-32S) Dev Board | 30-pin or 38-pin compatible pinout below |
| 1.28" Round 240×240 TFT (`GC9A01`, 4-wire SPI) | 3.3V logic, backlight PWM controllable |

### Recommended Parts to Add (~$15–$20 total)
| Component | Recommended Part | Purpose |
|---|---|---|
| 6-Axis IMU (Accel + Gyro) | **MPU6050** (GY-521) | Detects hard braking, acceleration, cornering (I2C) |
| GPS Module | **NEO-6M** or **ATGM336H** (with ceramic antenna) | Real-time speed (speedometer & reactions) + UTC time/lat/lon for automatic sunset dimming (UART) |
| Microphone Sensor | **MAX9814** (preferred, auto-gain) or **MAX4466** | Music volume & beat detection for dancing (ADC1) |
| Buzzer | **Passive** 5V/3.3V piezo buzzer (+ 100Ω resistor or NPN transistor) | Multi-tone chirps, alerts, happy jingles (PWM) |
| Mode Button (optional) | Momentary tactile push button | Rear/side press to cycle mode or mute buzzer |
| Power | 12V-to-5V USB car adapter or buck converter (≥1A) | Clean ignition-switched power (no LiPo needed) |

### Conflict-Free GPIO Pinout (ESP-WROOM-32)
All pins below avoid flash pins (6–11), strapping pitfalls (0, 2, 12, 15), and ADC2 (which conflicts with Wi-Fi):

| Subsystem | Signal | ESP32 GPIO | Notes |
|---|---|---|---|
| **GC9A01 TFT (VSPI)** | SCL / SCK | `GPIO 18` | Hardware VSPI clock |
| | SDA / MOSI | `GPIO 23` | Hardware VSPI MOSI |
| | CS | `GPIO 5` | Hardware VSPI CS0 |
| | DC | `GPIO 27` | Data/Command |
| | RES / RST | `GPIO 26` | Hardware Reset |
| | BLK | `GPIO 32` | LEDC PWM backlight brightness |
| **MPU6050 IMU (I2C)** | SDA | `GPIO 21` | Default I2C SDA |
| | SCL | `GPIO 22` | Default I2C SCL |
| **GPS (UART2)** | GPS TX → ESP RX2 | `GPIO 16` | 9600 baud NMEA |
| | GPS RX → ESP TX2 | `GPIO 17` | Optional config TX |
| **Mic Sensor (ADC1)** | OUT | `GPIO 34` | Input-only **ADC1** (safe with Wi-Fi active) |
| **Passive Buzzer** | SIG | `GPIO 25` | LEDC PWM tone generation |
| **Mode Button** | BTN | `GPIO 14` | Active-low with `INPUT_PULLUP` |

---

## 6. Software Architecture

### Toolchain & Build System *(Agent's Call — Confirmable)*
- **PlatformIO (Arduino framework for ESP32)** is recommended because `TFT_eSPI` pin definitions can be injected cleanly via `platformio.ini` build flags (`-DUSER_SETUP_LOADED=1`, `-DGC9A01_DRIVER=1`, etc.) without manually editing global Arduino library headers. *(If the user prefers Arduino IDE, the same C++ source structure can be wrapped in a `.ino` sketch with a local `User_Setup.h` note.)*

### Core Modules
1. **`DisplayManager` & `Renderer`**
   - Owns `TFT_eSPI` and a single 240×240 8-bit `TFT_eSprite` framebuffer (`57.6 KB`) pushed to the GC9A01 via SPI DMA / `pushSprite(0, 0)` at 40 MHz SPI clock.
   - Provides reusable gauge-polish primitives: outer radial smooth arcs (`drawSmoothArc`), eased value interpolation, crisp speed/G-force HUD pills, and compact custom pixel/vector icons.
   - Controls backlight PWM (`GPIO 32`) with separate configurable **Day** and **Night** brightness levels.
   - **Night Dimming:** Supports manual override (Web UI toggle or long-press on the mode button) plus an optional **Auto-GPS Sunset** mode. Auto mode reuses the same GPS module's UTC date/time and lat/lon to compute solar elevation angle (dimming automatically after sunset/before sunrise with zero timezone or DST setup required; stays on Day brightness until a GPS fix is acquired unless manually toggled).
2. **`PersonalityEngine` (State Machine & Face Animator)**
   - Runs a spring/eased animation model for two expressive eyes (position X/Y, width, height, eyelid tilt/squint, pupil dilation), mouth/accessory layer, and background accent ring.
   - **Reaction Priority (highest wins, with hold/cooldown timers to prevent flicker):**
     1. **Hard Braking** (longitudinal G < `-brakeThreshold`): Wide-eyed shock / braced squint + red outer warning arc + short alarm chirp.
     2. **Hard Acceleration** (longitudinal G > `+accelThreshold`): Hyped/pushed-back eyes + speed lines + orange/cyan boost arc + rising chirp.
     3. **Hard Cornering** (lateral |G| > `cornerThreshold`): Eyes and face lean smoothly into the turn + directional side arc.
     4. **Music Dancing** (mic beat/energy detected while not in a high-G event): Rhythmic bobbing eyes, happy/vibing expression, bouncing equalizer bars + floating music note icons.
     5. **Speed Reactions** (GPS): Sleepy/yawning after prolonged 0 mph; windblown/excited eyes above configurable highway threshold; subtle speed pill along the bottom arc when moving.
     6. **Idle Moods**: Cycles naturally every ~15–60 minutes (happy, chill, curious, mischievous, sleepy) with natural blinking and occasional glance-around eye movement.
   - **Display Modes** (cycled via optional button or Web UI):
     - **Companion Mode (Default):** Full Mochi face in the center with a subtle, modern outer gauge arc showing live G-force or speed accents.
     - **Speedometer Gauge Mode:** Crisp automotive round speedometer (smooth radial arc, tick marks, large digital speed, peak speed/G readout) with a mini reactive Mochi face tucked inside the dial.
3. **`SensorHub`**
   - **`ImuSensor`:** Probes MPU6050 at `0x68` (or `0x69`) on boot. Supports one-tap **"Zero / Calibrate Level"** stored in NVS so any dash tilt angle becomes `(0, 0, 1g)` baseline. Applies low-pass filtering to reject road vibration while keeping sharp braking/accel spikes crisp.
   - **`MicSensor`:** Samples `GPIO 34` (ADC1) at ~2–4 kHz in short bursts (or FreeRTOS task on Core 0) to compute DC-removed RMS energy and rolling-average beat detection (works with both MAX9814 and MAX4466). Auto-gates when silent or unconnected.
   - **`GpsSensor`:** Parses UART2 NMEA via `TinyGPSPlus` (non-blocking). One single GPS module provides speed (MPH/KMH), satellite count, fix status, and UTC date/time + lat/lon for automatic solar-elevation night dimming.
   - **`SimulatorOverride`:** Allows the Web UI to inject virtual G-force, beat triggers, or speed values with an auto-expire timeout so all animations and sounds can be tested immediately without sensors wired.
4. **`BuzzerAudio`**
   - Non-blocking note queue using ESP32 LEDC PWM (`GPIO 25`). Plays short retro-cute chirps (boot jingle, brake yelp, accel whoosh-chirp, mode click) without blocking the animation loop. Respects global mute and volume/duty setting.
5. **`WebPortal`, `OtaUpdater` & `ConfigStore`**
   - Starts a Wi-Fi Access Point (`Dottie`, configurable password, `192.168.4.1`) with mDNS (`dottie.local`) and optional Wi-Fi Client (STA) mode for connecting to a phone hotspot or home Wi-Fi.
   - **Wi-Fi OTA Updates (`min_spiffs.csv` dual-app partition):**
     - **Offline Web UI Upload (Primary):** Upload a compiled `firmware.bin` directly from your phone browser while connected to the `Dottie` AP (works with no internet on the AP; your phone can grab the `.bin` over 5G, then upload it directly to the gauge).
     - **Optional STA / Hotspot Update Check:** Because an ESP32 acting as an offline AP cannot route its own outbound traffic over a phone's 5G directly, Settings also supports optional STA Wi-Fi credentials (e.g., phone Mobile Hotspot or home Wi-Fi) so the ESP32 itself can check a remote URL/release when desired.
   - Serves a lightweight, dark-themed single-page mobile Web UI (embedded PROGMEM HTML/JS, no internet required):
     - **Live Dashboard:** Current mood, mode switcher (Companion / Speedo), Day/Night brightness toggle, live G-force, speed, mic level, sensor connection badges.
     - **Desk Simulator:** One-tap buttons for *Hard Brake*, *Hard Accel*, *Left/Right Turn*, *Music Dance*, and a *Speed* slider.
     - **Firmware Update (OTA):** File-picker upload for `firmware.bin` with progress bar + optional remote update check when on STA/hotspot Wi-Fi.
     - **Settings (persisted in NVS `Preferences`):**
       - IMU thresholds (brake, accel, corner) + **"Zero / Calibrate Now"** button + axis orientation flip
       - Mic sensitivity & dance toggle
       - GPS units (MPH / KMH) & highway-excited speed threshold
       - Buzzer mute / enable
       - Day & Night brightness levels, Night Dimming mode (Manual / Auto-GPS Sunset), color theme (Cyber Cyan, JDM Red, Sakura Pink, Matrix Green, Amber), and screen rotation (0°/90°/180°/270°)
       - Optional STA Wi-Fi credentials (phone hotspot / home Wi-Fi)

---

## 7. What's Left to the Builder

- Exact eye/mouth bezier or geometric proportions, easing curves, and pixel-art icon bitmaps (music notes, flames, Zzz, sweat drops).
- Specific buzzer chime note arrays and durations.
- Exact beat-detection smoothing window and MPU6050 low-pass alpha tuning (adjustable via Web UI).
- Web UI CSS layout details and JSON REST API endpoint paths.
- FreeRTOS core pinning (e.g., rendering + animation on Core 1, Wi-Fi/web + mic/GPS sampling on Core 0).
