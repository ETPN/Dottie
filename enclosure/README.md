# Dottie 3D-Printable 52 mm Gauge Enclosures

Modular automotive gauge shells for both supported Dottie hardware builds, plus a shared detachable 12° on-dash stand. Every part shares a standard **52 mm (2-1/16")** pod barrel (`Ø 51.7 mm` OD), so either Dottie shell can sit in the included dash stand **or** slip directly into an aftermarket 52 mm A-pillar / dash gauge pod.

## Files

### Ready-to-Slice Binary STLs (`enclosure/stl/`)

| File | Build | Dimensions (mm) | Purpose |
| :--- | :--- | :--- | :--- |
| `dottie_128_body.stl` | 1.28" ESP32 | `64.0 × 64.0 × 74.0` | Deep 52 mm gauge barrel, `Ø 32.8` chamfered bezel, `38.8 × 46.4` front display pocket, axial sled rails |
| `dottie_128_pcb_sled.stl` | 1.28" ESP32 | `45.8 × 19.3 × 58.0` | Dual-deck carrier: lower bay for **ESP-WROOM-32**, upper mezzanine for **MPU6050**, **WWZMDiB SD**, **MAX4466 mic**, & **12 mm buzzer** |
| `dottie_128_rear_cap.stl` | 1.28" ESP32 | `51.7 × 51.7 × 4.5` | Rear cap with USB cutout, MicroSD slot, `Ø 7.2` MODE button hole, GPS pass-through, acoustic slots, `4× M2.5` + `2× M4` |
| `dottie_185_body.stl` | 1.85" S3 | `58.6 × 58.6 × 36.5` | Compact stepped 52 mm shell: `Ø 45.8` bezel, `Ø 50.6` front PCB pocket, rear chamber for `20×30 mm` 8Ω 2W speaker |
| `dottie_185_rear_cap.stl` | 1.85" S3 | `51.7 × 51.7 × 4.5` | Rear cap with speaker acoustic grille, bottom USB-C slot, top GPS pass-through, `4× M2.5` + `2× M4` |
| `dottie_dash_stand.stl` | Shared | `59.5 × 41.1 × 84.4` | Detachable split-clamp 52 mm pedestal with **12° driver tilt** & M3 pinch clamp |

### Parametric OpenSCAD Sources (`enclosure/`)
- `dottie_128_esp32.scad` (`part = "assembly" | "body" | "sled" | "rear_cap"`)
- `dottie_185_s3.scad` (`part = "assembly" | "body" | "rear_cap"`, `pod_mode = "52mm" | "60mm"`)
- `dottie_dash_stand.scad` (parametric `barrel_od`, `tilt_deg`, `collar_depth`)
- `build_stls.py` (pure-Python generator + strict 2-manifold watertight verifier)

---

## Printing Recommendations

> [!WARNING]
> **Do NOT use PLA** if Dottie will live on a car dashboard or near a windshield — cabin temperatures easily exceed `60–75 °C` (`140–167 °F`) in sunlight and will warp PLA.

- **Material:** **ASA** or **ABS** (best UV + heat resistance up to `95–105 °C`). **PETG** is the minimum acceptable alternative for shaded dash locations.
- **Settings:** `0.2 mm` layer height, **3 perimeters/walls**, **20–25% Gyroid infill**.
- **Print Orientation (Zero Supports Needed):**
  - `dottie_128_body` / `dottie_185_body`: **Face down** (front bezel flat on build plate).
  - `dottie_128_pcb_sled`: **Rear-end down** (axial extrusion vertical).
  - `dottie_128_rear_cap` / `dottie_185_rear_cap`: **Flat** on build plate.
  - `dottie_dash_stand`: **Flat dash base down** (`Z = 0` on build plate; circular bore prints cleanly with bridging/3 walls).

---

## Hardware & Fastener BOM
- **4× M2.5 × 8 mm** screws (fastens rear cap into the 4 internal rear bosses)
- **1× M3 × 14 mm** bolt + **M3 nut** (pinches the `dottie_dash_stand` split-clamp collar around the 52 mm barrel; drill/ream the top ear clearance if using `build_stls.py` STL or use OpenSCAD STL)
- **3M VHB double-sided automotive tape** (or `2× M4` screws) for the dash stand base
- *(Optional)* **2× M4 × 10 mm** screws + standard 52 mm U-bracket if mounting into an in-dash 52 mm hole

---

## Assembly Order

### 1.28" ESP-WROOM-32 + Breakout PCBs
1. Seat the **1.28" GC9A01 display** face-down into the front `38.8 × 46.4 mm` pocket (`dottie_128_body`), routing its 7-pin/8-pin Dupont harness toward the rear.
2. Load the **ESP-WROOM-32** into the lower bay of `dottie_128_pcb_sled` (pins facing inward/upward into the central bay).
3. Mount the **MPU6050**, **WWZMDiB MicroSD**, **MAX4466/9814 mic**, and **12 mm buzzer** onto the upper mezzanine deck with double-sided foam tape or kapton tape (keep the MPU6050 flat and aligned with the car's forward/lateral axes).
4. Slide the populated `dottie_128_pcb_sled` into the barrel's left/right axial guide rails.
5. Route USB power, GPS wire, and optional MODE button through `dottie_128_rear_cap` and secure with `4× M2.5` screws.

### 1.85" Waveshare ESP32-S3
1. Seat the **Waveshare ESP32-S3-LCD-1.85** into the front `Ø 50.6 mm` pocket (`dottie_185_body`) with its USB-C port oriented downward (6 o'clock).
2. Tuck the included **`20 × 30 mm` 8Ω 2W speaker** into the `Ø 46.8 mm` rear chamber facing the rear cap grille slots.
3. Route the right-angle USB-C cable (and optional UART GPS wires) through `dottie_185_rear_cap` and fasten with `4× M2.5` screws.
