# The outlaw at the crossing

16 December · [Compare five views](compare.html) · [44 readings per renderer](results.tsv) · [Desktop checks](checks.txt) · [Play Inkwell](../inkwell/README.md)

**Two shrubs explain 55–56% of the difference in background brightness beside the outlaw at camp.** About ten brightness levels still separate the backgrounds after removing the shrubs. Changing the character’s coat or the fire intensity to compensate for this location would also affect the bridge and stairs. This check leaves the game and settings unchanged.

On Windows, open `E:\Roughshod\canyon-transfer\lanternlight\compare.html`. Toggle **Shrubs** to see the controlled change in Dust Devils. **Firelight** switches the point light on both sides. The flames stay visible. To try the current game, use **Play Outlaws.cmd**, **Play Camp.cmd** or **Play Pursuit.cmd** in the adjacent `inkwell` folder. The comparison fixes the actors in place on the four-room crossing. A normal expedition starts in a quiet room.

## What changes behind the outlaw

| Background on a 0–255 scale | Dust Devils | Same scene without two shrubs | Roughshod Linux | Roughshod Windows |
| --- | ---: | ---: | ---: | ---: |
| Firelight on | 113.92 | 127.01 | 137.22 | 137.59 |
| Firelight off | 109.72 | 122.81 | 133.23 | 133.62 |

The [reference capture](../../../../scripts/canyon-actors-reference.mjs) uses Dust Devils at `ffc1a9f`, seed 42. A separate control generates the same objects and consumes the same random draws. Before batching, it detaches the two ground shrubs within seven units of the entrance fire, including their ground shadows. The actor masks and eight-heading silhouettes match the originals byte for byte in all ten poses. Neither game loses any vegetation in play.

The [measurement](../../../../scripts/canyon-contrast-check.py) uses the same 1,206 pixels outside all three silhouettes at the middle offset. With the light on, removing the shrubs adds 13.096 brightness levels. That accounts for 56.2% of the 23.300-level difference on Linux and 55.3% of the 23.675-level difference on Windows. The comparable shares with the light off are 55.7% and 54.8%. These values apply to the background at one position. They do not measure visibility in motion or establish spacing parity in other rooms.

## Which characters still blend in

Positive numbers mean the body is darker than its own seven-pixel surround. This separate measurement uses each model's actual silhouette.

| View | Dust Devils | Linux | Windows |
| --- | ---: | ---: | ---: |
| [Outlaw on deck](compare.html#coat-deck) | −2.21 | +1.37 | +1.73 |
| [Outlaw at the lantern](compare.html#coat-lamp) | +4.67 | +0.31 | +0.93 |
| [Player on west stair](compare.html#stairs) | +24.50 | +5.43 | +5.64 |
| [Player under bridge](compare.html#road) | +21.17 | +32.22 | +32.54 |

The deck is the only sign reversal among 44 matched views per desktop. The lantern still has very low separation. The [fitted stair comparison](../brim/compare.html#fit) explains why a comparison with an unmodified Dust Devils room includes different cliff geometry. Review the outlaw while turning and walking before deciding whether a material change is justified.

## Reproduce

The initial capture on both desktops failed on the outlaw's stair pose. The old test compared the bent figure's 1.92951 height with the upright rig's 2.01293. The test now checks the original upright scale on every surface where the renderer fits the legs, then verifies the fitted sole and restored pose. No tolerance changed. CTest now includes `canyon_visibility` and `canyon_firelight` without writing screenshots. Both run the actual renderer and verify that drawing preserves the simulation. The five focused suites passed on both desktops.

Run the [three original capture commands and reference renders](../lamplight/README.md#verification) on the current checkout. Retain the same directory structure. From the repository root run

```sh
node scripts/canyon-actors-reference.mjs "$out/linux/firelight" ../test-isaac --camp-control
python3 scripts/canyon-contrast-check.py "$out" "$out/results.tsv" --camp-control
ctest --test-dir build -R '^canyon_(camp|actors|visibility|firelight|fire_walk)$' --output-on-failure
```

All 20 lossless 400 × 280 crops match their respective full captures. The six original reference crops were byte-identical to [Lamplight](../lamplight/README.md) and are shared. The two galleries passed on narrow and desktop viewports.
