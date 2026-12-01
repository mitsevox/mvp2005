# GV4E69-rev0

USA release, disc revision 0. `main.dol` SHA-1 `da6becdbea614d03c4b5eae9f8a0fb08e0a184dd`. What the disc holds: [docs/disc-inspection.md](../../docs/disc-inspection.md).

**Evidence regime: B (sibling debug data).** `main.dol` ships no symbols, map or DWARF; its own evidence is its strings (EA's `__FILE__` paths, asserts, djb2 type ids: [docs/names.md](../../docs/names.md)). Sibling evidence: linker maps of related EA builds (FIFA 2005, UEFA Champions League 2004-2005, GoldenEye, Medal of Honor and others; name matches in `refnames/`, [docs/reference-builds/](../../docs/reference-builds/README.md)) and the DWARF of EA builds that share code (nfsmw, GoldenEye, MoH). The disc's `files/data/libmatd.a` carries DWARF for 25 EA render objects built from the same headers: it is on MVP's own disc but belongs to a separate library, not `main.dol`, so it does not make this regime A. It gives types and members, not this executable's code (the export is private in `mitsevox/mvp2005-build`), and a claim read from it keeps fidelity's tier T1 where the matched code's offsets confirm it, but its origin is `related`; a row the matched code does not confirm says so.

**How the regime rules map here.** This target's evidence rows are in `evidence.tsv`; their evidence column starts with fidelity's tier (T1 to T4, docs/fidelity.md rule 1). Where CONTRIBUTING.md and `config/README.md` speak of origins: `target` is only evidence read from `main.dol` itself (strings, type ids, bytes); T1 read from the disc's libmatd.a DWARF and T2 from a related build are `related`; and T2 fixed by the compiler, T3 and T4 (whose reason starts `guess:`) are `inferred`, held to this regime's bar (reasoned in the row and uncontradicted by the target). Edge grades (`exact`, `provisional`) are not recorded per row yet; unit edges are in `filemap.tsv`.

| File | Purpose |
| --- | --- |
| `config.yml` | decomp-toolkit project input: the original, its hash, the symbol and split files |
| `build.sha1` | Expected hash of the relinked executable |
| `symbols.txt`, `splits.txt` | Every symbol and unit boundary |
| `ldscript.tpl` | The link script for SN's `ngcld` |
| `filemap.tsv` | Where the original source files begin and end ([docs/filemap.md](../../docs/filemap.md)) |
| `name_sources.tsv` | Frozen log of the name and type rows written before 2026-12-01, with their previous names, authors and dates; the rows themselves are in `evidence.tsv` |
| `linked_names.tsv`, `imported_units.tsv`, `disc_types.tsv`, `refnames/` | Library names, the imported units with their upstream commits, disc types, and reference-build name matches |
| `evidence.tsv` | The standard evidence table ([format](../README.md)): every game name, type and field (tiers T1 to T4: [docs/fidelity.md](../../docs/fidelity.md), rule 1) and the `source-form` rows |
