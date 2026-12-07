# Ground tile textures

One seamless texture per `GroundTileId`, named `<tile name>.png`, plus `cliff.png` (coast cliff strip). Built by `tools/build_art.py`, which downloads the CC0 sources into a cache folder and recolors/resizes them:

    python tools/build_art.py <cache dir>

Run from the repository root. Requires Pillow, numpy and `rsvg-convert`. The same script builds the HUD masks (`assets/ui/hud`) and tints the grass ink sprites in `assets/prefabs/environment.png`.

| Output | Source | Author | License |
|---|---|---|---|
| grass, forest, marsh, cliff | `sketchy/ground_palette.png` from the Sketchy Survival Pack | little-baboon | Purchased pack license (no redistribution of the raw pack) |
| sand | [Simple seamless tiles of dirt and sand](https://opengameart.org/content/simple-seamless-tiles-of-dirt-and-sand) (`Sand1_0.png`) | LuminousDragonGames | CC0 |
| road | [Simple seamless tiles of dirt and sand](https://opengameart.org/content/simple-seamless-tiles-of-dirt-and-sand) (`Dirt 1 .png`) | LuminousDragonGames | CC0 |
| snow | [Seamless snow texture](https://opengameart.org/content/seamless-snow-texture-0) (`snow01.png`) | GGBotNet | CC0 |
| rocky | [Handpainted rock ground texture 2k](https://opengameart.org/content/handpainted-rock-ground-texture-2k) (`rockondirty.png`) | PamNawi | CC0 |
| ocean | [4 hand painted ground textures](https://opengameart.org/content/4-hand-painted-ground-textures) (`sand_8.png`) | Drummyfish | CC0 |
