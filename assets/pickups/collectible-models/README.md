# Selected collectible models

Batch05 selected A/B/A adds BOGO Bombs250 as the complete Frontier TNT box, Breakfast25 as Town bottle05 with a heart label, and Steam Sale64 as the Town cash register with a percent tag. The box carries a small paired-stick badge. Reproduce with Blender running `scripts/export_supply_collectibles.py`; `supply-collectibles.manifest.json` records the exact parts, fitting, source/output hashes and authored badges. All three share the existing item renderer and pickup anchors; effects, price rules and collision remain unchanged. The user accepted the main-game appearance in batch05.

Batch04 adds selected Mom's Eye55: the complete Town lamp body/glass, centered at1.05 height, with an authored two-sided brass/cream eye badge. Reproduce with Blender running `scripts/export_eye_lamp.py`; `eye-lamp.manifest.json` records source parts and hashes. The existing item name, backward-shot rule, acquisition and pickup bounds remain unchanged. The user accepted the main-game appearance in batch04.

User selection on2026-11-22: A/A/A. Complete Town suitcase01 (body/lid), rope01 and cow skull01 provide the medicine case195, Whip Worm27 and Cricket's Head4 presentation. Original source geometry/material/UV data remain; the case has an authored two-color pill badge. Rope is tilted48 degrees, then darkened per draw for contrast. All models are uniformly fitted and centered on the existing item anchors; no collider or gameplay changes.

Reproduction:

```sh
/tmp/deathward-blender/blender --background --threads 2 --python-exit-code 1 --python scripts/export_collectible_models.py
```

`manifest.json` records complete prefab parts/transforms, source/output hashes and adaptations. Source pack files remain unchanged; derived assets retain owned-pack distribution restrictions. Native and web runtime staging includes all three GLBs. See `docs/reports/first-floor-model-batch-03/integration/README.md`. The user accepted the main-game appearance and pickup check on2026-11-22.
