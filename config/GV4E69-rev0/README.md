# GV4E69-rev0

USA release, disc revision 0. `main.dol` SHA-1 `da6becdbea614d03c4b5eae9f8a0fb08e0a184dd`. What the disc holds: [docs/disc-inspection.md](../../docs/disc-inspection.md).

**Evidence regime: B (sibling debug data).** `main.dol` ships no symbols, map or DWARF; its own evidence is its strings (EA's `__FILE__` paths, asserts, djb2 type ids: [docs/names.md](../../docs/names.md)). Sibling evidence: linker maps of related EA builds (FIFA 2005, UEFA Champions League 2004-2005, GoldenEye, Medal of Honor and others; name matches in `refnames/`, [docs/reference-builds/](../../docs/reference-builds/README.md)) and the DWARF of EA builds that share code (nfsmw, GoldenEye, MoH). The disc's `files/data/libmatd.a` carries DWARF for 25 EA render objects built from the same headers (types and members, not this executable's code; the export is private in `mitsevox/mvp2005-build`), read as `target` only where the matched code's offsets confirm it.

| File | Purpose |
| --- | --- |
| `config.yml` | decomp-toolkit project input: the original, its hash, the symbol and split files |
| `build.sha1` | Expected hash of the relinked executable |
| `symbols.txt`, `splits.txt` | Every symbol and unit boundary |
| `ldscript.tpl` | The link script for SN's `ngcld` |
| `filemap.tsv` | Where the original source files begin and end ([docs/filemap.md](../../docs/filemap.md)) |
| `name_sources.tsv` | The evidence behind every game name, one row per applied name (tiers T1 to T4: [docs/fidelity.md](../../docs/fidelity.md), rule 1) |
| `linked_names.tsv`, `imported_units.tsv`, `disc_types.tsv`, `refnames/` | Library names, the imported units with their upstream commits, disc types, and reference-build name matches |
| `evidence.tsv` | The standard evidence table ([format](../README.md)); empty here, because `name_sources.tsv` carries this project's evidence |
