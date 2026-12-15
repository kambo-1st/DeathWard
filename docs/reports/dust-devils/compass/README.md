# Compass · Keep the map accessible with items

15 December 2026 · [Compare the HUD](compare.html#full-640) · [Playtest](../review.html) · [Transfer decisions](../../../dust_devils_transfer.md)

## Try the change

Open `E:\Roughshod\canyon-transfer\compass\Play Guardian.cmd` on Windows. The [checkpoint](guardian.png) is a real fight on seed 42. On Linux, launch it with the following command.

```sh
python3 scripts/canyon-review.py --root build/compass --short-dev --site guardian
```

Press **Esc**. Click **Canyon Trails [M]** at bottom right. The map opens during combat and travel stays locked. Close it with **Esc**. The floating minimap opens the same map. Click the item at bottom left and press **Tab** to close the build screen. Dodge and check that the gold bar refills.

The [four river and fire launchers](four.txt) have fresh private checkpoints. The earlier Ledger release remains separate.

## Cause and fix

Collecting the first item replaced the lower-right shortcut with the build strip. Both the renderer and the input handler checked the number of owned items. The earlier HUD test counted meter pixels and checked the minimap against the dodge bar. That let the missing shortcut pass.

The canyon now places the build strip at the lower left beneath the boss bar. The protection timer also moves left, clear of the bar. The lower-right button uses the atlas panel and Roughshod lettering. Its world-input guard, click handler and renderer use the same physical rectangle. The ordinary expedition and exhibition retain their own layout.

The original Dust Devils `#openAtlas` at `ffc1a9f` measures 186 × 40 pixels with a 2.6vw right margin and 4vh bottom margin. The browser comparison loads the original font and disables transitions for stationary measurements. The right edge, top and height matched in all 14 frames per desktop. Width matched in 13. In [the compact boss fight](compare.html#loaded-640), the original bar overlaps the button. With a trinket equipped at 640 × 480, Roughshod uses 120.375 pixels of width to leave six pixels beside the drop target. The regular [640 × 480 entrance](compare.html#full-640) keeps the full width.

These are layout measurements. The lettering, hover treatment, inventory, hearts and unnamed boss bar remain Roughshod choices. Dust Devils draws its own HUD over the same scene in the comparison. The name above the boss appears only in the reference. The compact exception is visible in the gallery. Exact pixel agreement and human appearance approval remain open.

## Verification

* The [presence check](presence.tsv) found the shortcut in **0 of 9** earlier Linux frames with an item and **14 of 14** frames on each new build. The five additional cases have twelve owned items, a trinket and a live boss. The test samples the button interior for both a dark panel and visible lettering.
* The test clicks near the edges of the shortcut and minimap, closes each with Escape, then clicks the inventory. It checks which screen opened, unchanged duration, shots, movement destination and boss health at 640 × 480, 1024 × 768, 1368 × 797, 1920 × 1080 and 1280 × 800. The test restores the controlled loadout before finishing combat. See [Linux input](linux-ui.txt) and [Windows input](win-ui.txt).
* The [Linux](linux-hud-reference.tsv) and [Windows](win-hud-reference.tsv) browser reports give both button rectangles. The meter data for [Linux](linux-hud.tsv) and [Windows](win-hud.tsv) lists scene, dimensions, dodge readiness, boss health fraction and the two fill widths. Native widths remain within 1.1 pixels of the reference. The [damaged boss](compare.html#damaged) has 494 red pixels at 77.6% health. The bar disappears on defeat.
* [Linux](linux-metrics.txt) and [Windows](win-metrics.txt) retained at least 95.57% ink overlap in 20 quick-map comparisons and 99.81% fog overlap in five full-map states. The [GDS Linux](linux-gds.txt) and [GDS Windows](win-gds.txt) visitor, reset, input, helper and short-development regressions passed. The [build record](release.txt) identifies the binaries and checked source manifest.
* On [Linux](linux-replay.txt) and [Windows](win-replay.txt) the three recorded campaigns each matched their Ledger counterparts. Together they cover 18 floors and 128 fights before replay. The full [Linux](linux.txt) and [Windows](win.txt) reports include scene launches and fire checks. An initial test build used a conflicting local variable name. After correction both builds passed. Linux scene preparation was interrupted during the river capture and regenerated from the verified binary. The completed campaigns were retained.

## Remaining visual check

The [live guardian frame](guardian.png) includes a gold attack warning. The existing [helper policy](../../visual-helpers-toggle/README.md) leaves attack warnings visible. The boss windup uses the generic circle in `enemyWarning` even with helpers disabled. The boar also has an attack animation. Review the timing of the animal’s pose, the actual release and the ground warning together. This HUD change preserves the current attack cue and combat rules.

## Reproduce

Use the matching build and the adjacent Dust Devils checkout. The gallery uses the previous Ledger captures under `before` and the two current sets under `linux` and `win`.

```sh
root=/mnt/e/Roughshod/canyon-transfer/checks/next-hud
mkdir -p "$root"
build/deathward_gds_tests --canyon-atlas "$root/linux"
node scripts/canyon-atlas-reference.mjs "$root/linux" ../test-isaac
python3 scripts/canyon-atlas-metrics.py "$root/linux"
```

Once all three sets exist, run `node docs/reports/dust-devils/compass/capture.mjs "$root"` to copy the small frames and capture the bottom 168 pixels of the desktop views at native size.
