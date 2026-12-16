# Where the dry cliff meets the sand

16 December 2026 · [Compare the east landing](compare.html) · [42 measurements](coverage.tsv) · [Transfer plan](../../../dust_devils_transfer.md)

The original [Rimrock comparison](../rimrock/README.md) measured cliff coverage **after fitting the sand to Roughshod**. I described that test too broadly. It hid a visible difference along the lower edge of the cliff. The source contact remains open.

At `ffc1a9f`, Dust Devils builds the ground with `box(room, 0xffffff, 0, -0.55, 0, 410, 1, 410)` in `main.js` at line 744. Its top is at −0.05. The sandstone from `canyon.js` extends below that surface. Roughshod cuts the lowest shelf at 0 and projects its lower half onto the walking surface. The buried underlay at −0.05 sits beneath that surface. The earlier reference used a 500 × 500 plane at 0. The corrected reference reads the original box dimensions and transform directly from the pinned source. In both tests the cameras, fitted room sizes, rock geometry, driver and sample count are the same. The ground material is masked for this measurement.

| Comparison across 42 dry views | Pixels with unequal rock coverage |
| --- | ---: |
| Dust Devils ground box versus fitted plane in the same browser | 109,638 |
| Roughshod versus fitted plane, each desktop | 101 |
| Roughshod versus original box, each desktop | 109,644 |
| Roughshod Linux versus Windows | 0 |

Against the original box, 109,644 of 43,008,000 pixels differ (0.255%). In 109,634 of these Roughshod shows less stone. At 69,295 pixels both coverage samples change. This affects all 42 views. The east landing at seed 72 and 110% room scale has the largest count, 4,594 pixels. The [comparison](compare.html) switches between the original mask, the Windows mask and the two differences. Open `E:\Roughshod\canyon-transfer\ground-contact\compare.html` on the review machine. All four views were checked against the rendered browser output at full size.

This measures silhouette coverage only. It excludes colour, movement, rivers and ground texture. The 42 camera setups use fitted room and passage dimensions. Earlier experiments using an uncut rock fan against a plane at 0 tested a different target. Their lower residual counts do not establish parity with the game. Keep both Roughshod river types, the existing sealed upper rims and the closed walking surface when addressing the dry rock contact. Check feet, props, pits and shadows in motion. Changing the sand height alone could leave props suspended.

## Reproduce

The native builds were at `d04e8495`. The browser was Windows Chrome 158.0.8127.108 on the RTX 4070 Ti SUPER, using two samples per pixel. Use a fresh directory on E for `ROOT` and run the following from the repository under WSL.

```bash
mkdir -p "$ROOT/source" "$ROOT/fitted"
build/deathward_gds_tests --cliff-floor-audit "$ROOT/manifest"
for name in source fitted; do
    cp "$ROOT/manifest/views.json" "$ROOT/$name/"
    extra=()
    if [ "$name" = source ]; then extra=(--source-ground); fi
    "/mnt/c/Program Files/nodejs/node.exe" "$(wslpath -w "$PWD/scripts/canyon-cliff-reference.mjs")" \
      "$(wslpath -w "$ROOT/$name")" "$(wslpath -w "$(realpath ../test-isaac)")" \
      --contours --chrome --two-samples "${extra[@]}"
done
build/deathward_gds_tests --cliff-contours "$ROOT/linux" "$ROOT/fitted"
"$WIN_BUILD/deathward_gds_tests.exe" --cliff-contours "$(wslpath -w "$ROOT/win")" "$(wslpath -w "$ROOT/fitted")"
python3 docs/reports/dust-devils/ground-contact/measure.py "$ROOT/source" "$ROOT/fitted" "$ROOT/linux" "$ROOT/win" > "$ROOT/coverage.tsv"
```

The optional uncut diagnostic in the native test still uses the fitted plane. The measurement reads only the native coverage images. No gameplay or rendering code changed for this audit.
