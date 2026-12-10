# DeathWard Block Refined

The user rejected DeathWard Cut because it changed the preferred Block style
too much. This candidate returns directly to **DeathWard Block** (`149fea6b`)
and makes only small, letter-specific adjustments. It was developer-verified,
but the user rejected it as visually unchanged: "It looks same". It remains
uncommitted and is retained only as a comparison artifact.

- Font: `DeathWardBlockRefined-Regular.otf`.
- Full preview: `specimen.png`, rendered from the OTF.
- Comparison: `comparison.png`, preferred Block above, refined version below.

The overall proportions and every advance width remain the same. The stepped
S/G, bracketed B/D, upright three-stem W, slashed zero and all-caps lowercase
variants are retained. Local corner/opening/crossbar shifts are approximately
one to three pixels at the supplied reference's cap height. Light, independently
generated edge wear adds further small differences. There is no wholesale
redrawing, dotted zero, crossed seven, added outline or background.

All 62 edited letter/digit glyphs differ from the previous candidate. Their
vector silhouette overlap is 97.1–98.6%, used only to guard against another large
visual departure. This is not an originality or legal assessment. Counters and
spacing are preserved. Other glyphs retain the earlier Anton-derived shapes;
full language-specific typography is outside this iteration's visual scope.

Validation passed: CFF/OTTO loading, complete font-table decompilation, retained
glyph order and all 978 Unicode mappings; FreeType rasterization of every mapped
character and the 62 edited glyphs at 16/24/48/96/220 pixels. The game's bundled
`stb_truetype` also loads the OTF and rasterizes all 94 non-space printable ASCII
characters. Both previews were visually inspected. The preferred Block OTF
remains byte-identical. See `manifest.json` and `validation.json`.

Rebuild with Python, `fonttools`, `shapely==2.1.2`, and `pillow`, using
`python3 build_font.py`. Attribution and license are retained in the font and
`OFL.txt`.

The next direction is structural silhouette changes while preserving the heavy,
uneven Block style. See `../deathward-block-study/README.md` for the approved
six-letter checkpoint. Full-alphabet redesign and human visual acceptance remain
unfinished. Game integration and a commit have not been requested for this
rejected revision. Existing game fonts, renderer, gameplay, presets and build
configuration are untouched.
