# Ledger · Canyon map exports

15 December 2026 · [Transfer plan](../../../dust_devils_transfer.md) · [Compare the PNGs](compare.html#west) · [Ten-decision playtest](../review.html)

## Play

Open `E:\Roughshod\canyon-transfer\ledger\Play Route.cmd` on Windows. The launcher copies the save into a new session. On Linux, run the following command at the project root.

```sh
python3 scripts/canyon-review.py --root build/ledger --short-dev --site route
```

Press **Esc** to resume seed 42, then **M**. Choose **↓ MAP** for the numbered sheet and **↓ TERRAIN** for the clean image. Look in the session’s `maps` directory under `review-route-*` on Windows. Try the numbered PNG on a light background and a dark one. Follow the dashes down the stairs and look for the single row along the shared road. The gold line joins the two upper clearings.

The [four requested launchers](four.txt) use the same executable. **Play Boundary.cmd** starts beside the waterfall and **Play River.cmd** starts near the wagon. **Play Camp.cmd** starts at the entrance fire. **Play Fireplaces.cmd** opens the room with seven breakable fires. The Linux site names are `inlet`, `ford`, `camp` and `fires`, respectively.

## What changed

* The earlier survey saved the alpha left in the render target after blending. A PNG viewer blended that colour again. In the [Bedrock captures](before.tsv), 27–68 clean pixels and 4,040,279–4,511,668 numbered pixels per image had some transparency. Both 3172 × 1984 outputs now keep the rendered colour and write an opaque canvas, following Dust Devils’ `main.js` survey. The in-game fog still uses the original 1× image.
* The previous numbered map followed the complete walking paths. Both paths drew over part of the ground road. As in `trail.js` at `ffc1a9f`, the generator keeps the two mesa-to-fork branches separately. The renderer uses them only for the numbered key. It draws the trestle directly between the mesa centres. The full routes remain available to pathfinding.
* The key uses the radial gradient from `atlas.js`, including both colour stops and the shading beyond radius 850. The two trail strokes use widths 5 and 2.6, a two-unit dash and seven-unit gap, and round ends. Each stroke blends once across its joins.
* The [initial lettering trial](legend-first.png) placed ink close to the rim in 44 of 88 labels on each desktop. Bedrock had 26. The source’s 20-pixel Bar type measures about 14 pixels in visible digit height. Roughshod’s text function takes that visible height directly. Its own typeface now fits inside the ring with space for the one-pixel baseline offset. [Inspect the corrected legend](legend.png). The [trial counts](trial.txt) list build, layout, label count, empty labels and labels near the rim.

## Comparison with Dust Devils

The browser runs the terrain portion of the original `drawKey` at `ffc1a9f` on each build’s own clean terrain image. It uses the original projection fitted to Roughshod’s river margin. It reconstructs the branches from the first shared point on each full route, independently of the two new native branch arrays. Each has 26 points on these layouts. The largest projection difference was below 0.00017 logical pixels.

| Scene | Seed | Rooms | Size | Trail overlap in Bedrock on Linux | Ledger on Linux | Ledger on Windows |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| [Stair fork](compare.html#west) | 14 | 9 | 110% | 76.61% | 96.06% | 96.06% |
| [Outer edge](compare.html#wide) | 14 | 9 | 150%, 20 tiles | 78.54% | 95.90% | 95.90% |
| [Narrow legend](compare.html#key) | 5 | 12 | 110% | 67.52% | 96.15% | 96.15% |
| [Bridge](compare.html#bend) | 42 | 14 | 110% | 82.08% | 96.40% | 96.39% |

The [Linux](linux-keys.tsv) and [Windows](win-keys.tsv) results cover the image up to the fitted legend. The field measurement excludes only the interiors of numbered pins. The trail comparison excludes the badges and measures the intersection and union of pixels that changed by more than 20 levels in any channel from the browser’s no-trail image. It counts both extra and missing pixels. Mean trail error fell from 18.29–22.81 to 1.81–1.90 on a 0–255 scale.

The automated checks require a field mean error below 1, trail overlap above 95%, trail mean error below 5 and fully opaque PNGs. Each of the 88 numbers per desktop must contain ink and leave the band one to three physical pixels inside its ring clear. No labels failed. The room names, public numbering, typeface and space for Roughshod’s rivers follow the native game. The scores measure the overlay on a common photograph. They do not establish pixel identity, correct spelling or visual acceptance.

## Gameplay controls

* Both builds passed the same 23 selected canyon tests. The [release checks](release.txt) include the on-disk files produced by the actual map buttons. Tests exercised the entrance fire and all seven breakable fires. A lit fire took the player from six half-hearts to five and a susceptible spider from 20.8 HP to 10.8. Spent fires left both unchanged.
* Seed 38 ran five floors, seed 42 ran seven and seed 81 ran six. The [Linux](linux-replay.txt) and [Windows](win-replay.txt) runs each matched Bedrock on 767 actor observations and 36 end-of-floor summaries including replays. The three campaigns cover 128 fights before replay. Five combat and weather saves reopened on each platform.
* The first Linux test session stopped after 17 passes. The other six passed in a separate run. Windows replay jobs for seeds 38 and 42 were interrupted and rerun from the start. These counts include only the finished runs. [Linux evidence](linux.txt) and [Windows evidence](win.txt) include the scene checks. The Windows build used the existing Copper build directory. The playable package lives in Ledger.
* The four exported graph files per platform match Horizon on the same platform. The [Linux](linux-maps.tsv) and [Windows](win-maps.tsv) discovery checks retained at least 99.79% fog overlap. Toggling reveal off restored each image exactly.
* The route test compares the 159-point ascent, 43-point descent and 102-point return across five viewport sizes. See [Linux](linux-routes.tsv) and [Windows](win-routes.tsv). All 15 Windows route data files matched [Bedrock](bedrock-routes.tsv) byte for byte. The full screenshots differed. Within the route measurement, the ascent and return scores matched. The descent’s colour and edge scores varied slightly even in a [second run of the same executable](repeat-routes.tsv). Light-stroke overlap agreed across all three Windows runs. The largest change in the count of marked pixels between runs was one pixel per view.

## Reproduce the comparison

Use the test executable from the same build as the game. The reference script reads the pinned source from the adjacent Dust Devils checkout. The gallery expects Bedrock inputs in `before`, the native and browser captures in `linux` and the Windows captures in `win`.

```sh
root=/mnt/e/Roughshod/canyon-transfer/checks/new-survey
mkdir -p "$root"
build/deathward_gds_tests --canyon-bank-map "$root/linux"
node scripts/canyon-atlas-reference.mjs "$root/linux" ../test-isaac --keys
python3 scripts/canyon-atlas-keys.py "$root/linux"
node scripts/canyon-atlas-reference.mjs "$root/linux" ../test-isaac --rivers
python3 docs/reports/dust-devils/waterline/verify.py "$root/linux"
```

The [gallery script](capture.mjs) takes unscaled crops after all inputs are available. The [comparison page](compare.html) works offline with the committed images.
