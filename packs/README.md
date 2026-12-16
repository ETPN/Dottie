# Dottie GitHub GIF Face Packs

Dottie can browse and download multi-slot animated GIF packs directly from this folder over Wi-Fi (**GIFs tab → Browse GitHub Packs**) without reflashing firmware.

## Available Packs (14 Total)

All packs are rendered at `120×120` (integer-scales cleanly `2×` to `240×240` and `3×` to `360×360`) and include a per-pack `rev` content hash in `packs/index.json` so Dottie grays out up-to-date installed packs and shows an **Update** button whenever a pack changes on GitHub:

### Illustrated Chibi Anime Packs (12 Slots)
Includes all **12 reaction slots** (`idle`, `happy`, `brake`, `accel`, `corner`, `dance`, `dance2`, `dance3`, `scared`, `surprised`, `chime`, `sleepy`) — with 3 distinct dancing face reactions matching Dottie's 3 dance ring styles (`Dance 1 EQ`, `Dance 2 Groove`, `Dance 3 Rave`):

| Pack ID | Name | Style |
| :--- | :--- | :--- |
| `chibi-dottie` | **Chibi Dottie** | Pastel pink-to-cyan chibi anime companion with flower clips |
| `cyber-mika` | **Cyber Mika** | Cyberpunk twin-tails anime chibi with glowing cyan trim |
| `kitsune-yuzu` | **Kitsune Yuzu** | Golden-eared anime fox-girl with crimson scarf and emerald eyes |
| `neko-sora` | **Neko Sora** | Silver-haired anime cat companion with icy-blue eyes |

### Procedural & Retro Packs (10 Slots)
Includes **10 reaction slots** (`idle`, `happy`, `brake`, `accel`, `corner`, `dance`, `scared`, `surprised`, `chime`, `sleepy`; `dance2`/`dance3` automatically fall back to `dance`):

| Pack ID | Name | Style |
| :--- | :--- | :--- |
| `neon-pulse` | **Neon Pulse** | Cyber-cyan glowing eyes with pulsing synthwave aura |
| `cozmo-bot` | **Cozmo Bot** | OLED rounded-square cyan robot eyes with scanlines |
| `pwn-cyber` | **Pwn Terminal** | Phosphor-green ASCII kaomoji terminal faces |
| `neko-pixel` | **Neko Pixel** | 8-bit pixel cat with pointed ears and `:3` mouth |
| `mecha-visor` | **Mecha Visor** | JDM tactical angular visor slits and chin vents |
| `retro-crt` | **Retro Amber CRT** | Classic warm amber car-dash CRT pixel face |
| `arcade-ghost` | **Arcade Ghost** | Retro pixel phantom with shifting eyes and bounce |
| `sakura-kawaii` | **Sakura Kawaii** | Pastel pink anime starry eyes and drifting petals |
| `synth-shades` | **Synth Shades** | 80s retrowave visor sunglasses with equalizer |
| `turbo-tach` | **Turbo Tach** | LED-segment eyes with 5-bar boost shift lights |

## DIY GIF Conversion & Adding a Pack
- **Convert existing GIFs for round displays:** `npx gif4mcu your_face.gif --display gc9a01 --max-kb 150`
- **Add a pack to this repo:**
  1. Create `packs/<pack-id>/` using lowercase `[a-z0-9_-]` characters (`<= 24` chars).
  2. Add square `GIF89a` files (`120×120` or `240×240`, `<150 KB` each) for any of the 12 reaction slots (`dance2`/`dance3` optional; falls back to `dance`).
  3. Register the pack in `packs/index.json` (or extend `packs/generate_packs.py` and re-run it).
