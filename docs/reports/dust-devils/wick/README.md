# Wick · Lanterns at the crossing

[See the 21 views](compare.html) · [Five remaining contrast differences](contrast.webp) · [Measurements](frames.tsv) · [Playtest checklist](../review.html)

Open `E:\Roughshod\canyon-transfer\wick\Play Crossing.cmd` or run `build/wick/deathward --short-dev --canyon-crossing --seed 42` on Linux. Keep the Original view. Walk under the bridge and then climb the stairs. Watch the metal tops of the four lanterns fade with the boards. Their glow stays visible. **Play Span.cmd** opens the crossing in a generated expedition.

## How the lamps work

Dust Devils at `ffc1a9f` builds a lantern in `main.js` from two dark cylinders, a warm emissive core and two independent glowing sprites. The four housings on the trestle belong to the deck. Underneath, the deck materials use 19% opacity and stop writing depth. The additive sprites stay lit.

[WesternScene](../../../../src/render/WesternScene.cpp) now assigns the four mounted lamps to the same draw pass as the deck. Previously the generic prop test could miss a plank and assign a different opacity. The [lighting shader](../../../../src/render/CanyonLight.hpp) applies the source housing colour, glass colour and emission to the two parts of the existing Western lantern. Emission precedes fog. The faded fixtures blend in linear light with the [deck](../kindling/README.md) before the glow. Fixed lights at the river and other sites also use the lit material. An unlit spare lantern keeps its ordinary surface. Geometry, the glow sprites and their positions, other styles, tuning and gameplay are unchanged.

## Measurements

The [control](../../../../scripts/canyon-lantern-control.mjs) renders each Dust Devils frame again, checks that the PNG matches the ordinary source capture byte for byte, and projects the four original glass centres. It then hides the three groups of four cylinders and their shadows, retaining both glow layers. Under-bridge views start with the faded material in a fresh browser session as in Kindling.

[The comparison](check.py) uses 17 × 17 pixel squares around the projected centres, skipping clipped posts and those behind the introductory message. A pixel qualifies when hiding the fixtures changes any channel by more than two levels. Mean absolute RGB error uses the same source pixels before and after the change, on a scale of 0 to 255. The gallery preserves unscaled RGB crops from the actual 1280 × 800 frames. Use **Earlier build** for Parchment and **Hide source fixtures** for the diagnostic.

| Deck | Views improved per desktop | Sample pixels | Linux before → now | Windows before → now |
| --- | ---: | ---: | ---: | ---: |
| Solid | 8 of 8 | 4,987 | 35.05 → 32.74 | 34.80 → 32.56 |
| Faded | 13 of 13 | 10,019 | 6.57 → 5.65 | 6.55 → 5.64 |

These results cover the fixtures. The Synty lamp has a different shape. The character checks use a separate measure, the brightness of a seven-pixel surround minus the brightness of the character. Positive means the surroundings are brighter. The silhouette masks stayed identical across the two native builds in all 42 views on each desktop.

| View | Dust Devils | Linux before → now | Windows before → now |
| --- | ---: | ---: | ---: |
| [Stationary outlaw](compare.html#coat-lamp) | +4.67 | −2.46 → −2.15 | −1.82 → −1.51 |
| [Moving outlaw](compare.html#pass-3) | −6.08 | −7.37 → −7.14 | −6.98 → −6.74 |
| [Sixth pose](compare.html#pass-5) | −3.24 | +8.32 → +8.62 | +8.79 → +9.09 |
| [Bee](compare.html#bee-lamp) | +35.66 | +16.47 → +16.15 | +17.11 → +16.79 |

The brightness order agrees in 37 of 42 views on both platforms, including nine of the ten walking poses. The [five exceptions](contrast.webp) appear in rows, with Dust Devils, Linux and Windows from left to right. The first two are the stationary outlaw and sixth walking pose. The [shrub test](../kindling/compare.html#pass-5) explains part of the second difference. The remaining rows show the west span, east landing and top of the chute. All five already differed in Parchment. The sixth pose, east landing and bee contrast moved slightly farther from the source. Of the 21 views outside the lamp comparison, only the two bridge ends changed the measured contrast at three decimals. The artwork still needs review in motion.

## Reproduce

Use the Parchment test program from `5e95eaa0` and the Wick test program with their matching assets. Point `out` at a shared empty capture directory. Set `platform` to `linux` or `win` on the respective desktop and set `parchment` and `wick` to the corresponding absolute paths to the two deathward_gds_tests executables. Use native paths for the Windows executable.

```bash
for scene in camera visibility span underpass; do
    mkdir -p "$out/before-$platform/$scene" "$out/after-$platform/$scene"
    "$parchment" "--canyon-$scene" "$out/before-$platform/$scene"
    "$wick"      "--canyon-$scene" "$out/after-$platform/$scene"
done
```

With the Dust Devils checkout beside Roughshod, run once from the repository root.

```bash
for scene in camera visibility span underpass; do
    path="$out/before-linux/$scene"
    driver=actors
    flags=()
    case "$scene" in
        camera) driver=camera ;;
        span|underpass) flags=("--$scene") ;;
    esac
    node "scripts/canyon-$driver-reference.mjs" "$path" ../test-isaac "${flags[@]}"
    node "scripts/canyon-$driver-reference.mjs" "$path" ../test-isaac "${flags[@]}" --lanterns
done
report=docs/reports/dust-devils/wick
python3 "$report/check.py" "$out" "$out/gallery"
cp "$report/compare.html" "$out/gallery/"
```

The [camera test](../../../../tests/canyon_camera_checks.hpp) checks the Synty housing and glass and follows all four deck transforms through 12 paired camera positions. The first test counted fixed lights elsewhere on the floor as well. The corrected test identifies the actual four deck posts. An interrupted build wrapper was restarted after the surviving Windows compiler finished. Windows Defender scanned the resulting executables. The initial local gallery probe could not read file-origin canvas data, so the browser check compares screenshots and reloads the document independently at each width.

## Gameplay checks

[Windows](win.txt) and [Linux](linux.txt) each passed the 26 canyon suites, six save checks and the visitor and tuning tests. Five complete replays covered 32 floors, 229 fights and 388 public room visits per desktop. The recorded encounter and exit comparisons against Parchment are listed under each seed. The two desktops agreed on [150 encounters and eight clears](../gauntlet/README.md#how-quickly-can-a-player-get-hit). All eleven selected checkpoints reopened.

The river checks cover 16 boundary and 20 interior crossings. At a live fireplace in room 5 of seed 5 the player lost one half-heart and the spider lost 10 HP. Spent fires left both unchanged. The separate approach test covered 14 lit and 14 spent fireplaces.

The launcher wrapper stopped while testing private copies of Camp on Windows and Fireplaces on Linux. We closed the remaining Camp test window, verified that both interrupted saves still matched their sources, then ran those two and the remaining checks again. The original Parchment review and user saves remain separate.

All 24 launches passed on each desktop. Both playtest pages passed the ten-step browser check at 1290 and 390 pixels wide, including comparison links and exported notes. All 21 lamp views, platform switching, the two diagnostic toggles, magnification and keyboard navigation passed. Rerunning the measurement script reproduced every lossless image and data file byte for byte.
