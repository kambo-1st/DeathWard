# Selected support details — batch14 A/A/A

These four static meshes are byte-identical to the selected previews. See `detail-models.manifest.json` for source/output hashes, complete prefab/component records and explicit fitting adaptations.

| Runtime mesh | Presentation |
| --- | --- |
| `beggar-cup.glb` | Complete owned Town cup. `CoinBeggarModel` applies the selected opaque tin finish and follows the miner's right palm. |
| `beggar-cue-token.glb` | Reduced version of the accepted owned gold token, shown only during the existing brief payment cue. |
| `miner-hat.glb` | Complete disconnected hat component from the accepted Miner01, grounded after blast destruction. |
| `shop-debris.glb` | Complete Frontier plank assembly, deliberately fitted low inside the existing remnant envelope. |

All use the normal model lighting/shadow passes. Existing body collision, donation/outcome rules, phase clocks and destruction are simulation-owned. Old primitives remain only as load-failure fallbacks. The worn miner, crate and shop cart are unchanged.

Reproduce from the repository root:

```sh
/tmp/deathward-blender/blender --background --threads 2 --python-exit-code 1 \
  --python docs/reports/first-floor-model-batch-14/candidates/export.py
python3 docs/reports/first-floor-model-batch-14/integration/stage-assets.py
```

The manifest retains candidate-stage metadata as provenance. Runtime hand attachment/fade are implemented in `CoinBeggarModel.hpp`; preview wording about pending integration describes that earlier stage. Original asset-pack usage rights apply.
