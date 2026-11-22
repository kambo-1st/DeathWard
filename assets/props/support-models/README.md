# Support actor models

Selected by the user as K-A/M-A/F-A on 2026-11-22. Runtime models replace the secret keeper and blood donation machine. The eagle uses the unchanged `assets/animals/eagle.glb` separately.

Reproduce with Blender:

```sh
/tmp/deathward-blender/blender --background --threads 2 --python-exit-code 1 --python scripts/export_support_models.py
```

Source geometry comes from retained Town and Frontier packs. `manifest.json` records exact prefabs, child transforms and hashes. Coffin body/lid and quarry engine/crate retain original mesh/material/UV content with explicit fitting transforms. The bottle is recolored red; pipe/cap/heart-sign geometry is newly authored. Broken variants rearrange original parts. No source pack file is modified. Keep these derived assets under the same owned-pack distribution restrictions.

Behavior and verification: `docs/reports/first-floor-model-batch-02/integration/README.md`. The user accepted the main-game appearance review on 2026-11-22.
