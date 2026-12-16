# Play the ten canyon checks

16 December 2026 · [Transfer decisions](../../../dust_devils_transfer.md) · [Map comparison](README.md) · [Review sheet](../review.html)

On Windows open **`E:\Roughshod\canyon-transfer\waypoint\Play Review.cmd`**. Press one number, then Esc in the game to resume a private copy. Choose **L** for later floors or **X** to leave the menu. The individual launchers still work. **Play Canyon.cmd** starts the main expedition.

On Linux run `python3 scripts/canyon-review.py --step 1` from the repository root. Change the number from 1 through 10 to choose a scene. To pin this exact build, append `--root build/waypoint`. The updated launcher prefers Waypoint when the selected checkpoint exists. The site, layout and late-floor commands remain available.

Open **Review.html** in the same build folder to see the in-game captures and mark each decision. **Export notes** saves a local JSON file with the build, decision, checkpoint, status and text. The page starts unreviewed. Export before closing the tab. No notes are sent anywhere.

| Windows | Linux step | What to try |
| --- | ---: | --- |
| 1 | 1 | Turn at Smuggler’s Perch. Look at the rock edge by the stairs. |
| 2 | 2 | Shoot out the campfire. Walk across the spent ring and check the tracks and props. |
| 3 | 3 | Cross the interior river. Compare **Play Shore.cmd** for the boundary river with a bridge and waterfall. |
| 4 | 4 | Cross the high bridge. Try **Play Chute.cmd** for the one-way drop. |
| 5 | 5 | Change direction in the wind and check the camera and haze. |
| 6 | 6 | Follow the outlaw down the stairs and look at the jacket against the cliff. |
| 7 | 7 | Move up from the landing, dodge and shoot on the slope. Earlier fights in this test scene are skipped. |
| 8 | 8 | Clear the floor 3 rail yard and take the reward. Check what carries over on descent. |
| 9 | 9 | Press M, select Clearing 6 and press Enter. Follow the return walk. |
| 0 | 10 | Watch the first guardian’s attack gesture, health bar and dodge meter. |

For a harder check open **Play Ambush.cmd** or run `python3 scripts/canyon-review.py --site ambush`. The recorded seed 42 fight on floor 7 starts with one half-heart and ten threats. A stationary player took a hit after 32 simulation ticks. The recorded input cleared the room and retained the half-heart. **Play Late Floors.cmd** on Windows and `--late 1` through `--late 9` plus `--late 0` on Linux cover the [ten saved starts and fights](../gauntlet/README.md#play). They retain the recorded health and inventory.

## Evidence and limits

[Verification results](review-checks.txt) · [150 encounter entries](encounters.tsv) · [Map and river tests](suite.tsv)

Both desktop builds recorded and replayed seeds 3, 38, 2, 81, 42 and 15. Together these cover 36 floors, 258 fights and 436 visits on each platform. The four-floor run hit Roughshod's existing projectile limit during a chain of effects. The game suppressed overflow and finished the replay. The native limit remains in place. The detailed entry comparison uses seeds 42, 2 and 15. All 150 entries and eight selected clears matched between the platforms. Both platforms also passed expedition settings, rail clearance and visibility checks.

The original 20 staged checkpoints on each platform kept their hashes. The game reopened 16 additional recordings from the matching executable build. A second staging pass rechecked them and wrote zero files. The Windows menu check used temporary commands to record the selected launchers. Linux selection checks intercepted process startup and verified the private copies. During development an incomplete interception launched one Linux Perch copy, which was closed. Both launch paths are intercepted in the corrected check. Individual game windows were not manually played through the menu.

The repository and both local review pages passed ten-step navigation, image loading, link checks and JSON export at 1290 and 390 pixels wide. The repository page retains historical comparison images. Each staged page uses frames from its own platform. Automated notes are test data only. Visual, sound and difficulty approval remain open. The [marker, shading and silhouette differences](../../../dust_devils_transfer.md#what-remains) remain visible review items.

## Reproduce

Use the [campaign commands](../gauntlet/README.md#repeat-the-checks) with this build. Add `--canyon-completion 38 OUT/canyon-play-38`, `--canyon-completion 81 OUT/canyon-play-81`, `--canyon-completion 3` and `--canyon-dust OUT/canyon-play-air` to the runs of the matching `deathward_gds_tests`. Stage the normal review with its sites and landing first. The helper below checks the game binary, invokes the matching native save checker and adds missing files. Conflicting files stop the copy.

```sh
python3 scripts/stage-canyon-moments.py build/waypoint build "$LINUX_RECORDINGS"
python3 scripts/stage-canyon-moments.py "$WINDOWS_REVIEW" "$WINDOWS_RELEASE" "$WINDOWS_RECORDINGS"
python3 docs/reports/dust-devils/gauntlet/verify.py "$LINUX_RECORDINGS" "$WINDOWS_RECORDINGS"
python3 docs/reports/dust-devils/waypoint/check_review.py "$WINDOWS_REVIEW"
node docs/reports/dust-devils/waypoint/check_review.mjs "$WINDOWS_REVIEW"
```

The Windows command above uses mounted paths from WSL. The browser check uses Playwright from the neighbouring Dust Devils checkout.
