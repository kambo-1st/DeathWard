# Field Surgeon — selected B/A/A

**Archived art only, 2026-11-29.** The user removed the surgeon from gameplay. These assets are retained, but the game does not load, render or package them. The former integration is preserved under `docs/reports/model-batch-16/archive`; the description below records the retired setup.

The user selected these models on 2026-11-29:

- `surgeon.glb`: complete PolygonWestern Businessman, original shirt/waistcoat and original prefab atlas, adapted to the existing surgeon role. The inspected packs contain no dedicated doctor. The established humanoid conversion retains all 2,042 triangles and reuses the named Idle/Walk clips with normalized four-influence skinning.
- `table.glb`: complete Frontier table, rotated and uniformly fitted to approximately 2.10 wide × 0.80 high × 1.40 deep.
- `case.glb`: complete Town suitcase01, fitted to approximately 0.52 × 0.18 × 0.45.
- `bottle.glb`, `cup.glb`: intact owned Town medical-dressing props.

All five files match the selected candidate bytes. [manifest.json](manifest.json) records source paths, hashes, complete prefab parts and conversion details. The cream/teal medical badge is an authored role cue drawn separately by [SurgeonModel.hpp](../../../docs/reports/model-batch-16/archive/SurgeonModel.hpp). No pack-authored doctor or medical insignia is claimed.

The standing character is 2.2 units high; feet are grounded from the sampled pose. The table is centred 1.1 units ahead, with case/bottle/cup resting on its actual top. The entire station faces toward the room centre (or its entry for a centred objective), keeping the furniture toward the open interior; the original interaction objective stays fixed. Existing run duration drives idle/conversation presentation without a new clock or RNG. Main-game mesh lighting and shadows share the same transforms. Failed asset loading retains the previous procedural service presentation.

This replaces visuals at the existing generated surgeon site. The service first becomes eligible on the **fourth displayed floor** (zero-based index 3). Availability, prices, healing, capacity, interaction ranges, collision and save rules are unchanged.

To regenerate, run `docs/reports/model-batch-16/candidates/export.py` in Blender, then `python3 docs/reports/model-batch-16/integration/stage-assets.py` from the repository root. The staging script refuses to replace an installed asset with differing bytes. Preserve the original owned Unity packs to reproduce the character conversion after temporary-file cleanup.
