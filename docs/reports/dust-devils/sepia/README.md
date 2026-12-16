# Trail bends in the full map

16 December 2026 · [Compare 18 matched crops](compare.html) · [Routes](routes.tsv) · [Shadows](shadows.tsv) · [Quick map](mini.tsv) · [All ten checks](../review.html)

## Play

On Windows open `E:\Roughshod\canyon-transfer\sepia\Play Northwest.cmd`. On Linux run `python3 scripts/canyon-review.py --root build/sepia --site northwest --short-dev`. Press Esc, then M. Select Clearing 6 below the gold boss marker. Inspect the turn in the dashed trail, press Enter to walk it, then try the return trip. The launcher copies the save before play.

Use **Play Canyon.cmd** to start a fresh expedition. **Play Boundary.cmd** and **Play River.cmd** open the two Roughshod river layouts. At **Play Camp.cmd**, resume with Esc and hold the right mouse button while aiming at the fire. Three hits extinguish this instance. **Play Fireplaces.cmd** opens seven other fires. Use the checkpoints supplied with this build. **Review.html** opens the offline comparisons and saves review notes.

## What changed

Dust Devils at `ffc1a9f` draws a five-pixel SVG path with a 6/11 dash pattern, round ends, miter joins and a drop shadow. In Relief, the two outside edges and a separate wedge were rounded to the pixel grid independently. Sepia intersects the outer edges before drawing each bend. Both segments share that point. The inside corners stay in place even when a dash ends very close to a turn. Above four radii the join uses a bevel. The quick map already used this construction and retains its flat ends. The [geometry tests](../../../../tests/canyon_atlas_checks.hpp) cover both turn directions, short legs, the miter limit and a reversal.

This changes the rendering of a selected path. It adds no settings and leaves the camera, route search, travel restrictions, player controls and save format in place.

## Comparison with the Dust Devils browser

Six routes at ten sizes from 640 × 480 to 3840 × 2160 on each desktop give 120 matched views. We compare the same routes with and without selection and exclude markers. A channel change greater than 12 counts towards the combined mask. Light overlap counts positive changes. Overlap is the intersection divided by the union. RGB error is the average absolute channel difference out of 255 over the combined mask. These values describe the selected trail only.

| Views | Mean RGB error, Relief → Sepia | Mean overlap including shadow | Mean light overlap |
| --- | ---: | ---: | ---: |
| All 120 | 0.834 → 0.799 | 97.537% → 97.582% | 99.119% → 99.120% |
| Northwest 60 | 0.935 → 0.883 | 96.798% → 96.892% | 98.985% → 98.972% |
| Central 60 | 0.734 → 0.714 | 98.275% → 98.273% | 99.253% → 99.268% |
| Shaded part of the northwest views | 1.028 → 0.980 | 95.469% → 95.583% | 98.946% → 98.938% |

RGB error fell in 114 views, rose in four and tied in two. Combined overlap improved in 47, declined in 46 and tied in 27. The [640 × 480 northwest trip](compare.html#win-outbound-640x480) went from 86.03% to 88.31% with the light line still at 100%. The largest loss was 0.386 percentage points on the Linux descent at this size. The shaded part of the [ridge](compare.html#linux-ridge-640x480) reached only 82.84%. At widths of at least 1280 the lowest combined overlap was 95.85%. Antialiasing and the browser shadow still differ. Visual approval remains open.

The two quick map sweeps produced 384 crops per desktop. All RGB pixels matched the prior Linux build. Against the original browser the lowest overlap was 94.353% on the range sweep and 94.838% on the snap sweep. The first attempt to run the prior Linux executable from a scratch folder failed to locate assets. Repeating it beside its packaged assets gave the baseline used here.

## Game checks

[Windows](win.txt) · [Linux](linux.txt)

Each desktop passed 26 selected canyon tests, the visitor and editor checks and five campaign replays. The replays covered 32 floors, 229 fights and 388 public room visits. Recorded body and exit events matched Relief across all five seeds. The entrance fire and 14 other fire targets went out from actual hits. Contact checks cover lit and spent fires, enemies, immunity and dodge. The six map trips also check the room sequence on foot.

## Repeat the image checks

Run the two native test builds beside their respective assets. Use a fresh absolute output root with `before` and `after` subfolders, each containing `linux` and `win`. Run `deathward_gds_tests --canyon-routes OUTPUT` with these directory names and flags under each platform. Use Windows paths for the native Windows executable.

| Directory | Extra flags |
| --- | --- |
| center | none |
| rim | `--perimeter` |
| center-extra | `--displays` |
| rim-extra | `--perimeter --displays` |

For each group generate the reference once from the before directory. Use identical group flags for the browser and metrics. For example, with `ROOT` set and all captures ready, run the following for the Linux rim.

```bash
ref="$ROOT/before/linux/rim"
node scripts/canyon-atlas-reference.mjs "$ref" ../test-isaac --routes --perimeter
for phase in before after; do
    out="$ROOT/$phase/linux/rim"
    python3 scripts/canyon-route-metrics.py "$out" --reference "$ref" --perimeter > "$out.tsv"
    python3 scripts/canyon-route-metrics.py "$out" --reference "$ref" --perimeter --shaded > "$out-shaded.tsv"
    python3 scripts/canyon-route-metrics.py "$out" --reference "$ref" --perimeter --shaded --components > "$out-parts.tsv"
done
```

Only the two rim groups need the shaded and component files. Once all groups are ready, run `python3 docs/reports/dust-devils/sepia/measure.py "$ROOT" "$ROOT/report"` and copy [compare.html](compare.html) beside the generated data. For the quick map use `--canyon-map-range OUTPUT` and `--canyon-map-snap OUTPUT` in separate directories. Run `node scripts/canyon-atlas-reference.mjs OUTPUT ../test-isaac --range` then `python3 scripts/canyon-atlas-metrics.py OUTPUT --range` in each.
