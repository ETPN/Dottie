# Dottie GitHub GIF Face Packs

Dottie can browse and download multi-slot animated GIF packs directly from this folder over Wi-Fi (**GIFs tab → Browse GitHub Packs**) without reflashing firmware.

## Adding a Pack
1. Create a folder `packs/<pack-id>/` using lowercase `[a-z0-9_-]` characters.
2. Add square `GIF89a` files (`120x120` or `240x240` recommended, `<150 KB` each) named after any of the 9 reaction slots:
   - `idle.gif`, `happy.gif`, `brake.gif`, `accel.gif`, `corner.gif`, `dance.gif`, `scared.gif`, `surprised.gif`, `chime.gif`
3. Register the pack in `packs/index.json`.
