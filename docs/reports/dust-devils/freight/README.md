# Mine carts and hot coals

**14 December · Roughshod canyon expedition.** [Slide between 18 combat pairs](compare.html) · [Transfer plan](../../../dust_devils_transfer.md) · [197 playable saves](launches.txt)

## Play a fight

Run `python3 scripts/canyon-review.py brazier --short-dev` from the project root and press **Esc**. Look left of the player. A lit cart is moving across the yard. The launcher copies the save into its own directory. Each launch starts in the main game with the recorded inventory and tuning.

| Replace `brazier` with | What to look for |
| --- | --- |
| `crosswind`, `lastglow`, `doused`, `ashes` | Follow cart 890. The flame disappears but the cold ring and chassis continue down the track. |
| `delivery`, `freight` | Look at the crate against the lip of cart 537. |
| `bend`, `impact`, `damaged` | Follow cart 1530 around the turn. Look for the white hit flash and the darkening boards. |
| `kiln`, `firecart`, `shipment` | See both loads from the other yard. |
| `spark`, `smolder`, `cooling` | Follow a coal from the air to the ground. Its core dims as it loses health. |
| `cinderfall`, `charcoal` | Check the flatter coal beside the cliff. The spider can obscure it after landing. |

These are separate checkpoints. The [gallery](compare.html) follows the recorded inputs. Live play can change the outcome. The main game can also start a fresh run with `./build/deathward --canyon-expedition --seed 38 --short-dev`. Game Tuning is available from Pause.

## Geometry and fire

The canyon appearance uses existing models. The cart pose comes from the simulated carrier, so it remains visible if it outlives its rider. The load follows the rider and sits just inside the rim. Lighting, shadows, bounds and culling use the same poses. The ordinary ground campfire keeps its existing renderer. No asset, rule, setting, preset, collision, rail path or save format changed.

| Role | Model under `assets/` | Placement |
| --- | --- | --- |
| Cart | `enemies/quarry/cart.glb` | Place the lowest treads on the rail crown, 0.07 above the path. |
| Moving fire | `props/campfire/campfire.glb` | Seat the ring 0.12 inside the rim and attach the fire to it while lit. |
| Crate | `props/breakable-models/tnt-box.glb` and `tnt-box-broken.glb` | Inset by 0.08 while riding. A ground crate or broken boards rest on the ground. |
| Coal | `props/hazard-models/rock-angular.glb` and `rock-ore.glb` | Lift both stone and hot core with the actor. Shape varies by subtype. |

The [mesh measurement](wheels.py) reads the lowest vertices on both axles. The two edges of each tread are 0.340436 and 0.368664 from the cart centre. Scaling by 0.55 / 0.35455 puts each tread centre on its rail, with [less than 0.00001 units error](wheels.txt) on straight sections. The front and rear wheels are part of one rigid model. They follow the current tangent and can deviate from the centre of a rail in a tight bend. Independent wheel articulation and continuous contact through curves are unverified.

[Linux](linux-actors.txt) and [Windows](windows-actors.txt) exercised 32 empty carts, 128 straight wheel contacts, 192 cargo states and 128 coal states. Tests cover both loads, the ground models, visibility at the doors, spent states, coal lift, flame positions and bounds. Two of the four supported coal subtypes appeared in these campaigns. Helpers remain off by default.

## Coverage

Nine campaigns per platform recorded and replayed 54 floors, 657 public room visits and 388 fights. [Campaign summaries](campaigns.txt), [scene state](scenes.txt), [actor records](samples.tsv) and [per-identity totals](cast.tsv) agree across platforms. The summaries and actor records excluding visual selection match the previous Linux run. The same 2,155 observations now include 2,136 loaded models, up from 2,124. The twelve changes are six moving fires, four crates and two coals. The count includes one observation per identity of each actor in each fight, including spawned actors and transformations.

[Initial placements](initial-roster.tsv) for [64 seeds](initial-seeds.tsv) cover 385 floors and 11,330 actors. There are 176 procedural selections across 42 identities. Every one of the 13 identities still using procedural visuals in the campaigns is in that sample. The [combined list](remaining.tsv) is a lower bound. The [six rail yards](initial-tracks.tsv) also retained their clearance outside entrances.

## Verification and limits

- All 18 [before-and-after images](differences.txt) are Roughshod combat frames taken at matching ticks on Linux. All 18 [save payloads](save-digests.txt) match byte for byte after excluding the outer checksum line and 64-byte build fingerprint. No migration of old saves was attempted. The gallery [works at two widths](gallery.txt). The initial browser test found one missing selector, which was restored before rerunning all 18.
- The [Linux](actors.md) and [Windows](windows-actors.md) 116-view comparisons to Dust Devils retained each platform's prior measurements. The [18 cliff comparisons](cliffs.txt) retained the earlier results. These controls do not establish a Dust Devils visual match for the new carts and coals. The rail encounter and models belong to Roughshod. The visual target for this change is legibility with helpers off at gameplay zoom. Human approval remains open.
- [Linux](linux-suite.txt) and [Windows](windows-suite.txt) passed 26 selected tests each. [Linux graphics](linux-graphics.txt) and [capture checks](linux-captures.txt) passed. The two platforms produced matching camp and dust traces. The main executables each opened six private starts in [Linux](linux-resume.txt) and [Windows](windows-resume.txt). All 197 checkpoint names agree. The previous checkpoint copies are in `preserved-leaps` under each build root.
- A terminated Linux compile resumed from its existing objects. A Windows test still linked against the old particle type until its translation unit was rebuilt. The Windows launcher later terminated early. CTest wrote its own final result. All nine game logs were complete. The separate actor, hatch, camp and dust checks were run again with successful exits.

## Reproduce

Build the main game and `deathward_gds_tests` in the same source revision. From the project root, use a fresh directory for captures. The Linux review helper looks for the matching executable in that directory. Link the executable and assets from this build.

```sh
python3 docs/reports/dust-devils/freight/wheels.py
root=$(mktemp -d build/freight-review.XXXXXX)
for seed in 5 10 42 13 3 2 879 38 15
do
  build/deathward_gds_tests --canyon-completion "$seed" "$root/canyon-play-$seed" >"$root/canyon-play-$seed.log" || exit 1
done
build/deathward_gds_tests --canyon-actors "$root/actors"
node scripts/canyon-actors-reference.mjs "$root/actors" ../test-isaac
python3 scripts/canyon-actor-metrics.py "$root/actors"
ln -s ../deathward "$root/deathward"
ln -s ../assets "$root/assets"
python3 scripts/canyon-review.py --root "$root" brazier --short-dev
```
