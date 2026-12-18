# Western and Town actor props

## Player weapons

The player uses `rifle.glb`, the complete 820-triangle Western `SM_Wep_Rifle_01`. The [weapon catalogue](../../../docs/synty_weapons.md) lists the available rifles, shotguns and revolvers with source paths, a same-scale comparison and the export command.

## Canyon armor and mask

The [canyon hatches](../../../docs/reports/dust-devils/shells/README.md) combine the existing crate and spoked wheels with the iron plate, clay pot and ore from the hazard and breakable sets. The lid stone marks the current armor state. The same Western skull used by the throwers also moves from the split pursuer’s collar to the green spider. All attachments are cosmetic.

## Canyon cacti

The complete Town prefabs `SM_Env_Cactus_09` and `SM_Env_Cactus_08` each supply 556 triangles and the original atlas. Run `python3 scripts/export_canyon_lantern.py barrel-cactus` or `python3 scripts/export_canyon_lantern.py flower-cactus` from the repository root. See the [barrel](barrel-cactus.manifest.json) and [flower](flower-cactus.manifest.json) manifests for the source nodes and hashes. The original Town asset pack licence applies.

The [six growths](../../../docs/reports/dust-devils/growths/README.md) also reuse the existing grab bag and animated cockroach. Their coloured buds and eggs follow the live attack cycle. These attachments have no separate collision.

## Canyon wheels

`wheel.glb` contains the complete 376-triangle `SM_Prop_CartWheel_01` mesh from `assets/town/town.glb`. The [extractor](../../../scripts/export_canyon_lantern.py) finds its node by prefab name in the Town manifest and retains the original vertex data and atlas. Run `python3 scripts/export_canyon_lantern.py wheel` to reproduce the asset and [hashes](wheel.manifest.json). The original Town asset pack licence applies.

The [stone hazards](../../../docs/reports/dust-devils/wheels/compare.html) turn the wheel toward a volley or spin it while drawing loose stones inward. It has no separate collision.

## Canyon signals

`lantern.glb` contains the complete lantern node from `assets/western/western.glb`. The [extractor](../../../scripts/export_canyon_lantern.py) copies the original 536 triangles, vertex data, indices, atlas and both materials. Run `python3 scripts/export_canyon_lantern.py` from the repository root to reproduce the asset and [manifest](lantern.manifest.json). The original Western pack licence applies.

The lantern follows the animated collar on the signal callers and rides the returning quarry cart. See the [encounter comparison](../../../docs/reports/dust-devils/lanterns/compare.html).

## Canyon throwers

`bone.glb` contains a single connected bone from the Western `bones` mesh. The [Blender 4.5 extractor](../../../scripts/export_canyon_bone.py) follows shared positions across UV seams. It preserves 70 source triangles and the original material. [The manifest](bone.manifest.json) records the source and output hashes. Run `blender --background --python scripts/export_canyon_bone.py` from the repository root to regenerate both files.

The throwers wear the existing `skull.glb` and hold the bone during their windup. Both attachments are cosmetic. The original Western pack licence applies.

## Seated miner

`crate.glb` is the complete original crate node from `assets/western/western.glb`, retaining geometry, UVs and materials. `crate.manifest.json` records source/output hashes. Reproduce using Blender 3.6 and `scripts/export_actor_props.py`.

The crate supports the accepted seated Miner01 coin beggar. Its visual fitting does not define gameplay collision, timing or payments. Original Western asset-pack usage rights apply.
