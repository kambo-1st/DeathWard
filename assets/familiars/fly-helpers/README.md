# Friendly insect models

Selected A/A/A in model batch04: owned bumblebee for Halo of Flies10 and smaller owned honeybee for existing blue-fly attack helpers. These isolated variants use mint/blue bands, dark bodies and pale wings. Enemy assets remain unchanged.

`python3 scripts/export_fly_helper_models.py` reads the source flat UV palette into vertex colors and assigns an ally palette. Original positions, normals, UVs, indices, skin and animation binary data are preserved exactly; the exporter appends only COLOR_0 and changes the material's color source. It does not edit or generate any raster image. Both57-joint rigs retain all five original clips. Source/output hashes are in `manifest.json`.

`FlyHelperModels.hpp` uses Fly animation with existing saved expedition time and entity IDs; Root_M anchors the body at the existing actor position. Fixed visual scale is fitted against16 flight samples. Current velocity sets facing. No render clock, actor state, collision radius, targeting, damage or RNG draw is introduced. Native and web packaging include these assets; web execution and broader performance acceptance remain open.

These derived models retain the distribution restrictions of the owned animal pack. Do not replace the original enemy GLBs with these variants. See `docs/reports/first-floor-model-batch-04/integration/README.md` for the main-game check.
