# Artifacts cleanup review — 2026-11-13

The user first requested an audit, then explicitly authorized reclamation ("ok, reclaim"). **Cleanup completed on 2026-11-13: all20 reviewed directories were removed, reclaiming11.87GiB and increasing free space from6.01GiB to17.87GiB.** The canyon archive, original-history bundle, complete run01, all reports/logs/manifests and presets remain. [Execution record](cleanup-result.json). The folder is named `artifacts`, not `artefacts`; it is ignored by Git, so its retained backups still require separate preservation.

## Removed directories and preserved counterparts

| Exact location under `artifacts/` | Reclaimable space | Preserve instead |
| --- | ---: | --- |
| `canyon-prototype-2026-11-07/` | 5.53GiB | `canyon-prototype-2026-11-07.tar.zst`, its checksum and verification record |
| `deathward-push-repair-20261107T182441Z/review.git/` | 3.71GiB | `original-history.bundle`, its checksum, all repair/publication records and scripts |
| `linux-reproducibility-2026-10-03/run-02` through `run-10`: **only each `build/` and `dependency-source/` subdirectory** | 2.62GiB | Entire `run-01`, every run’s logs/manifests and all top-level reports/environment/source-input records |

Removed: **11.87GiB** in20 exact reviewed directories. [Original path/size manifest](candidates.json). No external hardlinks were found for regular files within these targets, so the estimate is not counting bytes retained by external hardlinks. No active process references into the artifacts folder were detected before the audit; this is a point-in-time check and must be repeated before later cleanup.

The expanded canyon copy has been removed. Extract the compressed artifact again before running its demo, following the [archive guide](../../../canyon_prototype_archive.md). The canceled prototype, its frozen source/assets/dependencies, original executable, postmortem and failed-trial evidence remain preserved in the archive, as requested by the user. The archive itself is **not** a cleanup candidate. Its deliberately excluded `rebuild/` directory contains generated CMake output that can be rebuilt using the preserved package.

The push-repair review clone has been removed. The main repository, original-history bundle and repair records remain intact. The operation did not prune Git objects, change branches or rewrite history. Keep the independent bundle locally or on a separately verified backup device; no off-machine backup was established by this audit.

## Verification performed

- **Canyon archive:** SHA256 matches the committed checksum record. Streaming archive comparison checked11,501 regular files plus the relative source/assets symlink against the expanded tree: zero mismatches, and no extra content outside the intentionally excluded generated rebuild directory. Nothing was extracted or changed. [Details](canyon-verification.json).
- **Push repair:** original bundle SHA256 matches its recorded hash, and `git bundle verify` confirms complete history. All17,976 objects in the review repository are also present in the main repository. The repaired split tip is an ancestor of current HEAD. Neither repository uses an alternate object store. The review clone contains no unique Git objects that this audit would discard. [Details](push-repair-verification.json).
- **Repeated Linux builds:** all10 runs retain matching recorded and run01 hashes for277 compiled/asset files per run. Each1,031-file dependency-source tree matches run01. Generated build metadata embeds different run paths, so the entire build trees are not claimed byte-identical. Keep one complete build and all per-run evidence. [Details](reproducibility-verification.json).
- **Hardlinks:** no regular-file hardlinks point outside the complete candidate set. [Details](hardlink-check.json).

## Retain / not yet reviewed for deletion

The compressed canyon prototype (~1.20GiB) and original Git-history bundle (~3.71GiB) are preservation material. Keep them and their integrity/provenance records. Also retain current shooting/map/view/combat presets, source4 review captures, Isaac research data, art samples and style-voting exports unless separately selected and verified. Several HTML galleries embed large images; their size alone does not establish that they duplicate all original output.

The earlier `/tmp` operation removed four exact paths and845 individually verified empty/duplicate logs, freeing about5.18GiB and increasing available filesystem space to approximately6GiB. [Cleanup result](../tmp-cleanup-2026-11-13/cleanup-result.json).

## Execution and remaining work

Before deletion, both large preserved archive hashes were recomputed, the history bundle verified again, all target files and retained run01 checked for changes since the audit, and process usage checked twice. No changes or active references were detected. Exactly the20 listed directories were removed using symlink-resistant directory deletion. Preserved paths and run01 were verified afterward; the main Git HEAD, index and tracked diff remained unchanged by deletion. Documentation was then updated separately to record cleanup and extraction instructions.

Including the earlier `/tmp` cleanup, approximately17.05GiB has been reclaimed. Smaller unique art/research/recovery files remain untouched and still need comparison before any further cleanup. No game changes were made by housekeeping; the source4 room’s human review and broader room/native acceptance remain pending, and the canceled canyon work remains preserved and paused.
