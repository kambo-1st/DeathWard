# Pocket · Hearts and supplies

[Compare the HUD](compare.html) · [Inventory measurements](inventory.tsv) · [Ten playable checks](../review.html)

Start `E:\Roughshod\canyon-transfer\pocket\Play Canyon.cmd` on Windows. The desktop minimum is 1024 × 640. **Play Guardian.cmd** goes directly to the opening boss. On Linux use `python3 scripts/canyon-review.py --site guardian --short-dev --root build/pocket`. The full inventory in the comparison is a stress test. Ordinary saves keep their own health and items.

## What changed

The hearts, supply text and active item used to keep shrinking while the Dust Devils meter above them stayed ten pixels high. At 640 × 480, subpixel gaps made four charges look like three. The new [layout](../../../../src/core/CanyonMap.hpp) uses a common scale for the inventory, with a minimum of 0.8 and a maximum of 1.5. Hearts stop growing at 1.15 to stay above the meter. The [renderer](../../../../src/render/Renderer.cpp) outlines the supply counts and leaves two whole pixels between charges. The [mouse test](../../../../src/core/Game.cpp) uses the same physical rectangle as the button.

The original Dust Devils layout at `ffc1a9f` supplies the anchors, dodge meter, boss bar and map. Roughshod keeps the font, hearts, counts, active item, charge, key bindings and developer tools. No tuning field, save format, combat value, world generation or booth presentation changed.

## What the captures show

The results below are the same on Windows and Linux. Label rows count scanlines containing letters in the interior of the button. Charge runs count distinct teal spans near the bottom edge. The browser comparison runs the original Dust Devils HTML and CSS on the same captured scene. Its reference life bar is full throughout. The retained heart icons are verified against Roughshod health.

| Window | Kindling label rows | Pocket label rows | Visible charges in Kindling | Visible charges in Pocket |
| --- | ---: | ---: | ---: | ---: |
| 640 × 480 stress test | 5 | 11 | 3 | 4 |
| 1024 × 640 minimum | No capture | 11 | No capture | 4 |
| 1024 × 768 | 11 | 11 | 4 | 4 |
| 1280 × 800 | 14 | 15 | 4 | 4 |
| 1368 × 797 | 15 | 15 | 4 | 4 |
| 1920 × 1080 | 20 | 21 | 4 | 4 |

In all six loaded views, the heart row has nine red icons and three blue ward icons. After a half-heart hit, the red fill at the sampled line measures 60 pixels. Using the flask restores it to 72 pixels and leaves zero lit charges. With a full inventory and a live boss, the minimap, map shortcut and build strip each accept their own clicks. After the fight a click two pixels inside the lower right of the resized flask empties the charge on the next simulation tick without firing or moving.

The original map button’s right and bottom offsets match in all 15 states per desktop. The 640 × 480 shortcut still shrinks to clear the boss bar. The [native check](../../../../tests/canyon_atlas_checks.hpp) compares meter fill to live health and cooldown, including the final disappearance of the boss bar. It also checks the item label and charge using the rendered pixels.

Fourteen states per desktop also have Kindling captures. Outside the upper-left inventory and the FPS region, Windows matched every prior pixel. On Linux, only the red channel at (968, 495) and (969, 495) in `full-1920` changed by one level. The 38 frames and unscaled regions in the viewer match their recorded pixels. Human review of text, combat timing and the boar gesture at play speed remains open.

## Game checks

The [Linux](linux.txt) and [Windows](win.txt) builds each passed 26 canyon suites, six save checks and the visitor and tuning tests. Five campaigns per desktop covered 32 floors, 229 fights and 388 public room visits. Recorded actors, exits, 150 entry measurements and eight resumed fight outcomes matched Kindling. Each desktop passed 24 launch checks and reopened all eleven selected checkpoints. The river tests included 16 boundary and 20 interior crossings. Fire checks covered the entrance and 14 approaches each to lit and spent fireplaces.

The boar guide contributed zero pixels with helpers off at frames 10 and 35. With helpers on, it contributed 3,222 and 2,842 pixels on Linux and 2,125 and 1,863 pixels on Windows. The separate [attack timing check](../sundown/README.md) records the release on frame 21. The 390 and 1290 pixel viewer checks covered both desktops, all seven scenes, the ten playtest pages and note export.

## Reproduce

Use the Kindling test binary from `8abbe698` for the before captures. Use the current test binary with its matching assets for the after captures. Run the commands below from the Roughshod root in WSL with the Dust Devils checkout beside it. Set `out` to an empty capture root on the Windows drive. Set `old_win`, `new_win`, `old_linux` and `new_linux` to paths to the respective `deathward_gds_tests` executables.

```bash
mkdir -p "$out"/{before,after}-{win,linux}
"$old_win" --canyon-atlas "$(wslpath -w "$out/before-win")"
"$new_win" --canyon-atlas "$(wslpath -w "$out/after-win")"
"$old_linux" --canyon-atlas "$out/before-linux"
"$new_linux" --canyon-atlas "$out/after-linux"
for os in win linux; do
    node scripts/canyon-atlas-reference.mjs "$out/after-$os" ../test-isaac
    python3 scripts/canyon-atlas-metrics.py "$out/after-$os"
done
report=docs/reports/dust-devils/pocket
python3 "$report/measure.py" "$out"
node "$report/capture.mjs" "$out"
ctest --test-dir build -R '^canyon_(atlas|actors)$' --output-on-failure
```
