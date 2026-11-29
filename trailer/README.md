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

Earlier cut scripts/configurations/reports document the development. Earlier movies, timelines and raw capture folders remain local; they are not required by the accepted timeline and are not all included in Git. Historical comparison scripts may require those older captures. Use the archive check above for the accepted checkpoint on a fresh checkout.
