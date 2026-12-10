# Stationary Horf model candidates

The user rejected the Frontier bandit for Horf because Horf remains stationary. The visual needs to make that behavior intentional. This follow-up supplies two actual owned-pack alternatives; the user subsequently selected **A**, now [integrated in the main game](../mounted-gun/README.md). B remains unselected. The wolf and miner remain unchanged, with no new acceptance inferred.

![Static Horf candidates](candidates.png)

| Choice | Owned asset | Fit and remaining work |
| --- | --- | --- |
| A | Western Frontier `SM_Wep_ChainGun_01` complete mounted gun | Reads as a fixed shooting emplacement. Would become an autonomous gun trap; mount/aim/recoil cues need fitting to Horf's existing single-shot cadence. The pack supplies static body, magazine and barrel meshes, not an implemented turret controller. |
| B | Western Town `SM_Env_Cactus_09` rooted barrel cactus | Rooted shape naturally remains in place. Would need a readable thorn-shot cue and visual distinction from harmless cacti. Thorn firing is a stylized presentation proposal, not an existing authored animation. |

Both preserve Horf12's stationary behavior, targeting/timing, projectile path, HP32 and radius0.65 if chosen. No moving-enemy conversion, rate change or other balance work is authorized by this visual choice. The thin ring shows the current collider; the fixed preview span1.5 is provisional and does not alter it. The original wheeled carriage and cactus ground contact are retained.

## What was checked

Two temporary GLBs were exported from existing town/frontier runtime meshes, using their recorded prefab transforms and original materials. All three mounted-gun parts and the complete cactus mesh are retained. No model/material/UV redesign, AI-generated images or runtime asset changes were made. `provenance.json` records source/output hashes, original prefab paths and exact components.

The existing C++ static-mesh/lighting/font path loads both assets and renders four views with fixed scale and ground contact at0.025. The output was visually inspected. This is a preview load/geometry check; firing adaptation, gameplay validation and human visual acceptance remain open.

Reproduce with:

```sh
/tmp/deathward-blender/blender --background --threads 2 --python-exit-code 1 --python docs/reports/first-floor-model-batch-01/stationary-candidates/export.py
python3 docs/reports/first-floor-model-batch-01/stationary-candidates/run.py
```

Exports remain in `/tmp/deathward-stationary-horf`. Current production code uses the selected mounted gun. The previous bandit implementation/evidence are preserved; the batch remains uncommitted.

## Next

A is integrated; inspect the current main-game review before the accepted batch commit. Wolf and Miner01 acceptance remain separate. The broader prop/familiar work, recorded Charger23.3/canyon-shadow failures, performance/native parity and cross-build migration remain open.
