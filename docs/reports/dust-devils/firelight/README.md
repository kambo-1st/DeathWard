# Campfire visibility · Timber

[Compare actors beside the fire](compare.html#bee-near) · [Earlier bridge coordinates](../trestle/compare.html#bee-camp) · [Camp placement and animation](../camp/README.md)

## Play the entrance

On Windows open `%LOCALAPPDATA%\Roughshod\canyon-transfer\timber\Play Camp.cmd`. On Linux from the repository root run `python3 scripts/canyon-review.py camp --short-dev`. Press **Esc** if paused. Walk around the stones and away along the track. The original seed 42 checkpoint stays separate. This is the generated entrance, with the player and no hostile actors. The bee and outlaw in the comparison are controlled test placements in the fixed crossing.

## Why the first comparison differed

Dust Devils uses a ranged cowboy for the bee’s role and a pursuer for the outlaw’s. Each column measures its own model and silhouette. The original frames used the same position relative to the **bridge**. The actor stood 1.64 units from the Dust Devils fire and 7.41 units from the Roughshod fire. Both fires are at the same offset from their own start room. The selected room sizes move the two entrances apart by 6.69949 units along Z. The light reaches six units. Only one actor was in range.

The new check measures offsets from each actual **fire**. The entrance at the fixed crossing has its own ring and firewood, just as the generated entrance does. This check uses the existing models, colour settings and flame animation. It changes no lighting parameters or game rules.

| Signed contrast at the original Dust Devils spot | Dust Devils | Linux | Windows |
| --- | ---: | ---: | ---: |
| Bee, cameras aligned to bridge | 51.59 | 25.74 | 26.07 |
| [Bee, aligned to fire](compare.html#bee-near) | 51.59 | 51.37 | 51.81 |
| Outlaw, cameras aligned to bridge | 32.44 | 11.88 | 12.44 |
| [Outlaw, aligned to fire](compare.html#coat-near) | 32.44 | 36.97 | 37.55 |

The light-on and light-off frames keep the same actor, camera, animation time and visible flames. A control assigns the north room as the active encounter for a single render so the normal renderer disables the start light. No gameplay advances. At 7.52 units, the mean actor brightness changed by less than 0.001 in all six comparisons. At the near spot, turning the light on raised the ranged cowboy’s brightness by 5.22 in Dust Devils and the bee’s by 3.96 on Linux and 3.98 on Windows.

Near the fire the bee’s contrast is close. Other backgrounds still differ. The largest remaining difference in these samples is the [outlaw 3.25 units away](compare.html#coat-middle). The body brightness differs by less than one point, while the local contrast differs by about 24. Inspect the plants and the shadow behind it. The measurements do not establish visual parity.

## Checks and limitations

- [Ten matched placements and both light states](readings.js) use identical 336 × 232 crops. The report checks floor height, projected feet to 0.003 pixels, roles, light response and lossless image export. The source probe reads the actual flame group and checks the active point light position, intensity and inactive state. The original [camp checks](../camp/README.md#gameplay-checks) cover native light binding and room transitions.
- [Original captures](controls.txt) were repeated to verify the new comparison mode did not change the bridge-relative test. A byte comparison initially failed on the live FPS display. Checking the changed pixels localized them to that text. All 32 native frames matched elsewhere and all 64 native masks matched exactly. All 48 source images matched. Both desktop builds passed the full 186 actor views and seven ground-contact checks. [Browser checks](browser.txt) exercised both display widths, all selections and the link to the earlier view.
- [Launch checks](launches.txt) used private copies and muted audio. The first visible Windows launch advanced the private copy by 4.18 seconds before closing. It reopened on the expected seed, floor and room. The check did not establish which input resumed it. A separate minimized launch preserved the private snapshot exactly. The Linux launch resumed paused on the first floor. Both original checkpoint hashes stayed unchanged.

## Reproduce

Build the current `deathward_gds_tests` on both desktops. Set `linux` and `windows` to separate capture directories, and run the second native command on Windows with its local paths. The source runner uses Dust Devils at `ffc1a9f`, the sibling project’s Three.js and Chromium via Playwright. NumPy and Pillow are needed for the comparison.

```sh
./build/deathward_gds_tests --canyon-firelight "$linux"
deathward_gds_tests.exe --canyon-firelight "$windows"
node scripts/canyon-actors-reference.mjs "$linux" ../test-isaac
python3 scripts/canyon-firelight-report.py "$linux" "$windows" build/firelight-review/views
cp docs/reports/dust-devils/firelight/compare.html build/firelight-review/
```

The previous bridge-relative series remains available as `--canyon-visibility`. The two placements answer different questions. Review both before changing a character’s exposure.
