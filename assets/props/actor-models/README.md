# Western and Town actor props

## Road, creek, riverbank and camp scenery

Run `blender --background --python scripts/export_canyon_stories.py` with Blender 4.5 from the checkout. The [exporter](../../../scripts/export_canyon_stories.py) keeps each complete mesh, original pivot and UVs, with the corresponding Synty pack atlas. Original asset pack licences apply.

| GLB | Pack | Source FBX |
|---|---|---|
| `wagon-wreck.glb` | Frontier | `SM_Prop_Wagon_Destroyed_01` |
| `spilled-sacks.glb` | Western | `SM_Prop_Sack_04` |
| `fallen-tree.glb` | Frontier | `SM_Env_TreeDead_Fallen_01` |
| `broken-barrel.glb` | Town | `SM_Prop_Barrel_Broken_01` |
| `screening-table.glb` | Frontier | `SM_Prop_Shifting_Table_01` |
| `camp-bed.glb` | Frontier | `SM_Prop_CampBed_01` |
| `log-seat.glb` | Frontier | `SM_Prop_LogSeat_01` |
| `camp-cup.glb` | Frontier | `SM_Prop_Cup_01` |
| `water-trough.glb` | Town | `SM_Prop_WaterTrough_01` |
| `hitching-post.glb` | Town | `SM_Prop_HitchingPost_01` |

Both Town models run along local X. The original trough includes two water triangles at Y 0.419. The game turns the hitching rail a quarter turn relative to the trough and leaves one side free.

The cot runs along local Z. The log runs along local X. The cup rests near one end of the split face at local X ±0.9. Its base height depends on that end of the mesh. Recheck both contact points in `CanyonProps::camp` if replacing the log.

The riverbank washing station reuses `gold-pan.glb` and `wood-box.glb` from the mine approach set. Local +X is the low end of the screen and faces the water.

## Mine approach

Run `blender --background --python scripts/export_mine_approach.py` from the checkout with Blender 4.5. The [exporter](../../../scripts/export_mine_approach.py) uses the Frontier source prefabs and their original atlas. The pan, wood box and stack of timbers share the scene with the existing Western crate and lantern.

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
