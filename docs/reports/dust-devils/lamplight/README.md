# Character visibility on the bridge and at camp

15 December · [Matched views](compare.html) · [44 readings per renderer](results.tsv) · [Play Watershed](../watershed/README.md) · [Status](../../../dust_devils_transfer.md#implementation-status)

The bridge deck is the only one of 44 measurements where the actor changes from brighter than the surroundings in Dust Devils to darker in Roughshod. The difference is small. The outlaw by the lantern has very little separation on both desktops. The previous status table incorrectly listed a reversal there as well.

On Windows open `E:\Roughshod\canyon-transfer\lamplight\compare.html`. Use **Outlaw beside the camp** and click **Firelight on** to switch off the point light while leaving the flames visible. For gameplay open **Play Outlaws.cmd** or **Play Camp.cmd** in the adjacent `watershed` folder. The comparison uses controlled poses in the fixed seed 42 crossing. The expedition entrance is normally quiet.

## What changed when the firelight went out

Signed contrast is the brightness of a seven-pixel strip around each character minus the brightness of its body, on a scale of 0 to 255. A positive value means the character is darker. This measurement alone cannot tell us whether the player can follow a moving target.

| Scene | Dust Devils | Linux | Windows |
|---|---:|---:|---:|
| [Outlaw on deck](compare.html#coat-deck) | −2.21 | +1.18 | +1.55 |
| [Outlaw by lantern](compare.html#coat-lamp) | +4.67 | +0.31 | +0.93 |
| [Outlaw at camp](compare.html#coat-middle) | +18.83 | +42.99 | +43.53 |
| Same pose with light off | +15.84 | +39.70 | +40.24 |
| [Player on deck](compare.html#deck) | +19.33 | +22.03 | +22.36 |
| [Player under bridge](compare.html#road) | +21.17 | +33.11 | +33.46 |

At 3.25 units from each fire the Windows contrast difference is 24.70 with the light and 24.40 without it. The background differs even when measured at exactly the same 1,206 pixels outside all three silhouettes. With the light on, that strip averages 113.92 in Dust Devils, 137.22 on Linux and 137.59 on Windows. The original shows foliage behind the outlaw. The fitted room shows sand. The body averages differ by less than four levels. The lighting, terrain, assets and presets remain unchanged. Review [vegetation around the camp](../plants/README.md#coverage) and the bridge silhouettes in motion before changing the materials.

## Verification

Used the Watershed binaries from `c80b3422` and the Dust Devils renderer at `ffc1a9f`. All 44 body, surround and contrast measurements reproduced [Glint](../glint/contrast.tsv) to three decimals for all three renderers. The new shared sample takes the pixels three to seven pixels outside the union of the projected masks. It excludes the first two pixels for antialiasing. The camera and enemy checks matched foot positions within 0.003 pixels. Near and distant control poses checked light response. The Synty bee is compared with the ranged role, which has a different silhouette.

All 30 web images matched the original 400 × 280 windows pixel for pixel. The first automated viewer check changed selections during a Windows image load. The rerun waited for decoding at each selection. Both copies passed at 390 and 1290 pixels, including both light states, platform selection and links. The ten-step review and note export passed. The 89 sampled Watershed files and both sets of 675 build inputs retained their original hashes.

For fresh measurements run the matching `deathward_gds_tests` on each desktop with `--canyon-camera`, `--canyon-visibility` and `--canyon-firelight`. Give each mode its own output under `$out/linux` or `$out/win` named after the mode without the prefix. From the repository root run

```sh
node scripts/canyon-camera-reference.mjs "$out/linux/camera" ../test-isaac
for group in visibility firelight; do
    node scripts/canyon-actors-reference.mjs "$out/linux/$group" ../test-isaac
done
python3 scripts/canyon-contrast-check.py "$out" "$out/results.tsv"
```
