# Roughshod trailer

The accepted version is **Fort scenes v2, 29 November 2026**: 30 seconds, 1080p/30fps, 350% canyon vegetation, three dust-storm shots and one boar appearance.

- [Watch the accepted movie](fort-scenes-v2/roughshod-30s-fort-scenes-v2.mp4)
- [Open the editable Blender timeline](fort-scenes-v2/roughshod-fort-scenes-v2-edit.blend)
- [Instructions for further changes](FURTHER_CHANGES.md)
- [Acceptance and verification](../docs/reports/trailer-fort-scenes-v2/README.md)

The accepted movie, timeline, 13 source clips, event/visual traces and three audio stems are committed. The timeline links to `fort-scenes-v2/source-media/`, not ignored `artifacts/` folders. It opens without a game build or temporary capture tools. Keep the repository's title image at its recorded path.

Check the preserved files from the repository root:

```sh
python3 trailer/fort-scenes-v2/verify_archive.py
```

Earlier cut scripts/configurations/reports document the development. The10 December repository checkpoint also preserves the existing earlier movies and timelines in Git. These are historical versions; the accepted Fort scenes v2 movie remains the production trailer. On 30 November 2026, the user authorized removal of the nine `artifacts/trailer-*` capture/encode folders; the accepted archive verified intact before and after cleanup. Historical comparison scripts and earlier editable timelines may now require recapturing or restoring their old media. Use the archive check above for the accepted checkpoint on a fresh checkout. See the [cleanup record](../docs/reports/maintenance/storage-audit-2026-11-30/README.md).
