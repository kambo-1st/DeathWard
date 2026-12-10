# Roughshod presentation stills

Six selected images extracted directly from the accepted 30-second trailer. Each PNG is 1920 × 1080 (16:9). They retain the trailer's original framing and colours, with no added text, retouching or upscaling. PNG encoding preserves the decoded video pixels; the source movie itself uses H.264 compression.

| Order | Image | Trailer time | Use |
| --- | --- | --- | --- |
| 1 | `01-canyon-firefight.png` | 00:03.367 | Suggested lead: canyon setting and mixed combat. |
| 2 | `02-queen-bee.png` | 00:25.000 | Large enemy and swarm. |
| 3 | `03-chain-reaction.png` | 00:00.267 | Explosions and destructible props. |
| 4 | `04-boar-encounter.png` | 00:22.533 | Airborne boar encounter. |
| 5 | `05-fort-locomotive.png` | 00:02.433 | Locomotive and Western setting. |
| 6 | `06-wagon-camp.png` | 00:13.133 | Wagons, tents and cookfires. |

`contact-sheet.jpg` previews all six; its labels appear only on the sheet. `roughshod-presentation-stills.zip` contains the six full-size PNGs, this guide and the selection metadata. `selection.json` records exact zero-based frame numbers and selection reasons. Some trailer combat rooms were staged using the actual game for capture; these images inherit that trailer context, rather than documenting an ordinary generated playthrough.

Re-export from the repository root with the installed Pillow and imageio-ffmpeg packages:

```sh
python3 docs/artifacts/roughshod-presentation-stills-2026-12-07/export_stills.py
```

The exporter verifies the accepted video hash, checks each PNG against its decoded source frame, records output hashes and validates the ZIP. Original movie, editable trailer, source assets and game settings remain unchanged. No new gameplay or trailer edit is included.

Selection review covered all 27 gameplay shots, followed by 18 alternate-frame comparisons for the shortlisted scenes. The final six-image sheet and full-size queen-bee frame were visually checked. This selection is ready for the user’s presentation review; platform-specific crops remain a separate export choice.
