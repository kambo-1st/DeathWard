# Frozen campaign migration fixtures

These are synthetic, fixed legacy wire-format fixtures, not user saves and not current saves relabelled as old versions. Each contains one interrupted history entry with a namespaced Yum Heart, money/statistics and a consequence. They use LF bytes and the original FNV-1a checksum.

- `campaign-v7.txt`: namespaced inventory, no active/trinket fields. Layout checked against `src/world/Campaign.cpp` at `a81f4d1c` (format7 writer/reader).
- `campaign-v8.txt`: adds the occupied Yum active slot with two charges; no trinket field. Layout checked against the version8 reader branch at `27d7691c`.
- `campaign-v9.txt`: also includes held Cancer39. Layout checked against the format9 writer/reader at `27d7691c`.

None includes the later donation bank/milestones (formats13/14) or trailing live-expedition snapshot field (format15). The fingerprint text is deliberately synthetic: legacy history preserves namespaced ownership without requiring the original package to be installed. Tests copy fixtures into temporary directories before loading them.

Keep these bytes stable as the current serializer evolves. Migration tests assert positive decoding before testing invalid charge or collectible/trinket namespace data; rejection must come from the intended validation gate.
