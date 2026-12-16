# Dottie 3D-Printable 52 mm Gauge Enclosures (Tool-Free)

Modular **100% tool-free** automotive gauge shells for both supported Dottie hardware builds, plus a shared detachable 12° snap-in dash stand. Every part shares a standard **52 mm (2-1/16")** pod barrel (`Ø 51.7 mm` OD), so either Dottie shell snaps into the included dash stand **or** slips directly into an aftermarket 52 mm A-pillar / dash gauge pod.

## How Everything Locks Together (Zero Screws)
1. **Rear Caps → Gauge Bodies:** **4-lug 45° bayonet twist-lock** with a fluted finger-grip rim. Align the 4 lugs with the rear bore gaps (45° counter-clockwise), push in flush, and twist **45° clockwise** to lock.
2. **PCB Sled → 1.28" Body:** **Slide-in axial rails** inside the barrel. Once the rear cap twists locked, it traps the sled and display cleanly with zero rattle.
3. **Gauge Body → Dash Stand:** **282° snap-in C-clip cradle** (`Ø 51.2 mm` ID). Press the `Ø 51.7 mm` barrel down through the top opening until it snaps in firmly with zero slide, rotate dead-level, and pop it out anytime by hand.

## Files

> Print **only** the shell set matching your build (`dottie_128_*` **OR** `dottie_185_*`), plus the optional shared `dottie_dash_stand.stl`.

### Ready-to-Slice Binary STLs (`enclosure/stl/`)

| File | Build | Dimensions (mm) | Purpose |
| :--- | :--- | :--- | :--- |
| `dottie_128_body.stl` | 1.28" ESP32 | `67.0 × 67.0 × 74.0` | Deep 52 mm barrel, `Ø 32.8` chamfered bezel, `Ø 39.4` keyhole display pocket + `29.0 × 27.8` 7-pin tab & Dupont wire relief bay, axial sled rails, 4 internal bayonet ledges |
| `dottie_128_pcb_sled.stl` | 1.28" ESP32 | `45.0 × 19.3 × 57.6` | Dual-deck carrier: lower bay for **ESP-WROOM-32**, upper mezzanine for **MPU6050**, **WWZMDiB SD**, **INMP441 / MAX4466 mic**, & **12 mm buzzer** |
| `dottie_128_rear_cap.stl` | 1.28" ESP32 | `52.6 × 52.6 × 11.0` | Fluted 4-lug bayonet cap with USB cutout, MicroSD slot, `6.3×3.8 mm` MODE button socket (`3×6×5 mm` tact switch), GPS pass-through, acoustic slots |
| `dottie_185_body.stl` | 1.85" S3 | `58.6 × 58.6 × 36.5` | Compact stepped 52 mm shell: `Ø 45.8` bezel, `Ø 50.6` front PCB pocket, rear chamber for `20×30 mm` 8Ω 2W speaker, bayonet ledges |
| `dottie_185_rear_cap.stl` | 1.85" S3 | `52.6 × 52.6 × 11.0` | Fluted 4-lug bayonet cap with speaker acoustic grille, bottom USB-C slot, top GPS pass-through |
| `dottie_dash_stand.stl` | Shared | `59.2 × 37.7 × 68.3` | Tool-free 282° snap-in C-clip 52 mm pedestal (`Ø 51.2 mm` ID) with **12° driver tilt** |

### Parametric OpenSCAD Sources (`enclosure/`)
- `dottie_128_esp32.scad` (`part = "assembly" | "body" | "sled" | "rear_cap"`)
- `dottie_185_s3.scad` (`part = "assembly" | "body" | "rear_cap"`, `pod_mode = "52mm" | "60mm"`)
- `dottie_dash_stand.scad` (parametric `barrel_od`, `tilt_deg`, `open_deg`, `collar_depth`)
- `build_stls.py` (pure-Python generator + strict 2-manifold watertight verifier)

---

## Printing Recommendations

> [!WARNING]
> **Do NOT use PLA** if Dottie will live on a car dashboard or near a windshield — cabin temperatures easily exceed `60–75 °C` (`140–167 °F`) in sunlight and will warp PLA.

- **Material:** **ASA** or **ABS** (best UV + heat resistance up to `95–105 °C`, and great springiness for the snap-in C-clip stand). **PETG** is the minimum acceptable alternative for shaded dash locations.
- **Settings:** `0.2 mm` layer height, **3 perimeters/walls**, **20–25% Gyroid infill**.
- **Print Orientation (Zero Supports Needed):**
  - `dottie_128_body` / `dottie_185_body`: **Face down** (front bezel flat on build plate — the 45° internal bayonet ramps print support-free).
  - `dottie_128_pcb_sled`: **Rear-end down** (axial extrusion vertical).
  - `dottie_128_rear_cap` / `dottie_185_rear_cap`: **Fluted rear face down** (`Z = 0` on build plate — the 45° lug ramps print support-free).
  - `dottie_dash_stand`: **Flat dash base down** (`Z = 0` on build plate).

---

## Mounting
- **3M VHB double-sided automotive tape** on the bottom of `dottie_dash_stand` (or slip the `Ø 51.7 mm` barrel directly into an aftermarket 52 mm gauge pod).

---

## Assembly Order

### 1.28" ESP-WROOM-32 + Breakout PCBs
1. Seat the **1.28" GC9A01 display** face-down into the front `Ø 39.4 mm` keyhole pocket (`dottie_128_body`) with its **7-pin header tab pointing down (6 o'clock)** into the `29.0 × 27.8 mm` tab & Dupont relief bay, routing its 7-pin harness toward the rear.
2. Load the **ESP-WROOM-32** into the lower bay of `dottie_128_pcb_sled` (pins facing inward/upward into the central bay).
3. Mount the **MPU6050**, **WWZMDiB MicroSD**, **INMP441 / MAX4466 mic**, and **12 mm buzzer** onto the upper mezzanine deck with double-sided foam tape or kapton tape (keep the MPU6050 flat and aligned with the car's forward/lateral axes).
4. Slide the populated `dottie_128_pcb_sled` into the barrel's left/right axial guide rails.
5. If using a compact **ATGM336H** GPS, tape its slim ceramic bar antenna along the inside top of the barrel facing upward (or route an external GPS antenna/cable out the top rear-cap hole). Route USB power and optional MODE button through `dottie_128_rear_cap`, press the cap into the rear bore (rotated 45°), and **twist 45° clockwise** to lock.

### 1.85" Waveshare ESP32-S3
1. Seat the **Waveshare ESP32-S3-LCD-1.85** into the front `Ø 50.6 mm` pocket (`dottie_185_body`) with its USB-C port oriented downward (6 o'clock).
2. Tuck the included **`20 × 30 mm` 8Ω 2W speaker** into the `Ø 46.8 mm` rear chamber facing the rear cap grille slots.
3. If using a compact **ATGM336H** GPS, tuck its slim bar antenna near the inside top of the rear chamber facing upward (or route external GPS wires out the top pass-through). Route the right-angle USB-C cable through `dottie_185_rear_cap`, press in (rotated 45°), and **twist 45° clockwise** to lock.
