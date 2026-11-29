# Batch15 A/A/A integration

The selected suitcase/map, owned story evidence and complete mission board now render in the main game. The four runtime meshes match the selected candidate bytes; the alternate suitcase is not installed. [Source and fitting](../../../../assets/props/scene-models/story-props.README.md) remain editable and reproducible.

The shared case and evidence rendering uses expedition lighting/shadows and leaves the existing low displays walkable. The map remains after inspection, matching the old presentation. Dry Creek uses the owned revolver on the ground; Railway Cutting retains the four shell cues. Survey Camp and Split Rock retain survey markings. The original noticeboard appears at the existing mission marker in Black Creek, Frontier and Fort Mercy through the town lighting/shadow passes. All three marker heights equal the navigation ground height. A fitted instance of the accepted owned fence post supports the board45cm above each marker, avoiding unsupported frame edges over uneven rocks/steps. Existing mouse targets, interaction ranges, quest text, quest gating, collision and rewards are unchanged. Procedural load-failure fallbacks remain.

## Interactive handoff

`--review-story-models --seed 42 --mute --save <isolated-review-save>` opens the ordinary main game with a labelled review control. The prepared handoff uses the complete165% preset,250% vegetation, helpers OFF and normal6/6 health. It supplies no items or currency. For inspection only, encounters at the generated review sites are cleared, using the existing debug-clear behavior and its normal resulting drops; this is not a combat balance test.

Resume, walk to the case/evidence and click it or press E. Close the letter/journal to continue. **Next scene** visits the tutorial case, the four existing story contexts, then the noticeboard in each of the three hubs; it wraps to a fresh case review. Scene changes resolve the review's prior expedition through the existing retreat/death path, in its isolated save. They do not affect an ordinary campaign. The hub entry positions are reachable viewpoints beside the original markers. Fort Mercy retains its existing arrival-quest gating: this review does not unlock its missions. Retry restores the current expedition review; Apply map changes remains available.

The launch arguments and save path are recorded in `interactive-launch.json`. The user accepted the combined appearance handoff ("nice, commit, whats next?"); [scoped acceptance](../human-acceptance.json) is included in this requested checkpoint. No separate manual verification of every interaction, full native parity or cross-build migration is inferred.

## Verification and limitations

- Native production build completes. Four candidate/runtime/staging hashes and14 protected source/settings inputs are checked; the previous executable is preserved separately. The source packs, navigation assets, simulation/quest rules and full original presets remain unchanged.
- The actual Game/Renderer review passes all eight scenes:120 exact rendered/undrawn movement steps, real mouse click-to-walk record inspection, letter/journal opening, retained records on revisit, current-format saves, retry and staged resizing at75% and150%. Three original hub locations remain reachable; Black Creek/Frontier use their normal mission interaction and Fort Mercy preserves its quest gate. Final hub views also exercise the actual Next Scene button and its input capture.
- Same-build record reload and a fresh-process rendered reload pass. This does not establish cross-build save migration; the project's existing build fingerprint intentionally rejects incompatible development snapshots.
- `arrival_quest` and `imported_town_navigation` pass after rebuilding the old test executables. `expedition` remains **failing** with `Invalid save collection size` in `saveCompatibility`. A diagnostic copy adds phase logging without removing assertions: plans, layouts, journey and witness approaches complete before the historical compatibility section fails. Test and persistence sources are unchanged by this batch. This failure is recorded, not counted as a passing suite or repaired here.
- Initial test runs used stale binaries that rejected the installed `boss_duke` command. Those were rebuilt. The first custom click fixture reversed Raylib's mouse-up/down event IDs and failed its second scene; corrected input produces all eight passing scenes. The actual review button test likewise uses a complete down/up click because UI buttons activate on release. Neither correction changed gameplay.
- No browser build, performance optimization or full native parity acceptance is claimed. Captured FPS values include screenshot/readback and first-load stalls and are not performance measurements.

The checklist is recorded in `verification.json`; source/runtime hashes are in `unchanged-inputs.json` and the asset manifest. Relevant logs, the diagnostic copy, captures and the actual Game review harness are retained here.

Reproduction:

```sh
python3 docs/reports/model-batch-15/integration/run-review.py
python3 docs/reports/model-batch-15/integration/run-review.py --boards
# Run --resume with the path written to final-review-save-path.txt.
python3 docs/reports/model-batch-15/integration/verify.py
```
