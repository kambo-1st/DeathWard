# Mounted gun: stationary Horf presentation

Selected candidate A, Western Frontier `Prefabs/Weapons/SM_Wep_ChainGun_01.prefab`, from the owned `assets/frontier/town.glb`. The original body, magazine and barrel retain their mesh, UV and material content. `manifest.json` records the source/output hashes and original placement transforms.

Reproduce with Blender 3.6:

```sh
/tmp/deathward-blender/blender --background --threads 2 --python-exit-code 1 --python scripts/export_mounted_gun.py
```

The exporter classifies the body's 54 disconnected components across UV seams, then separates complete components into the fixed carriage and upper mechanism. It preserves all 2,850 original body polygons: 1,636 carriage + 1,214 receiver. The original 52-polygon magazine joins the receiver; the original 358-polygon barrel stays separate. No new faces or replacement primitives are introduced. All three exports use the same original Y-up coordinates.

`MountedGunModel` supplies a presentation adapter: receiver traversal about the existing mounting cup, barrel rotation/recoil from saved Horf attack frames, and a flash gated by the existing successful shot. The carriage does not follow aim changes. Scale fits the retained radius0.65 actor and puts the barrel axis at the retained0.69 projectile birth height. The original long carriage extends beyond the circular gameplay body; it is visual geometry, not a new collider. The forward muzzle/pivot offsets are presentation adaptations; projectile origin, direction, collision and timing remain unchanged.

There are no authored animation clips or new turret mechanics. Status colors, shadows and silhouettes share the existing actor paths. Human appearance acceptance remains pending; see the main-game report at `docs/reports/first-floor-model-batch-01/mounted-gun/README.md`.
