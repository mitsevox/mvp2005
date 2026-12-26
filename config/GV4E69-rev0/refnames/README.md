# Reference names

Each TSV lists MVP Baseball 2005 (GV4E69) addresses whose code matched a function in one EA
reference build that ships a symbol file or linker map (the builds in
[docs/reference-builds](../../../docs/reference-builds/README.md)), with that build's name for it.
Names only: no code or data from any build is here.

Columns, tab-separated, no header row: MVP address, size, name in the reference build, the
reference build's object path. The object column is filled only where the build ships a linker
map (fifa05, sims2, uefa) and is empty for symbol-only builds. Names are as the source gives
them, so some are mangled and some demangled.

| File | Source build (GameCube) |
|---|---|
| bond.tsv | 007: Agent Under Fire |
| ff.tsv | Freedom Fighters |
| fifa03.tsv | FIFA Soccer 2003 |
| fifa04.tsv | FIFA Soccer 2004 |
| fifa05.tsv | FIFA Soccer 2005 |
| ge.tsv | GoldenEye: Rogue Agent |
| hp.tsv | Harry Potter and the Goblet of Fire |
| moh2.tsv | Medal of Honor: Frontline |
| moh3.tsv | Medal of Honor: Rising Sun |
| moh4.tsv | Medal of Honor: European Assault |
| nascar.tsv | NASCAR 2005: Chase for the Cup |
| nfsmw.tsv | Need for Speed: Most Wanted |
| nfsu.tsv | Need for Speed: Underground |
| sims2.tsv | The Sims 2 |
| uefa.tsv | UEFA Champions League 2004-2005 |

Two more files place whole library objects rather than single functions
([docs/filemap.md](../../../docs/filemap.md), "Library objects placed byte for byte"). They hold
MVP addresses, the object file's name and counts, with a header row:

| File | Source build | Made by |
|---|---|---|
| objalign-uefa.tsv | UEFA Champions League 2004-2005 | `tools/research/objalign.py` |
| objalign-fifa05.tsv | FIFA Soccer 2005 | `tools/research/objalign.py` |

One more file lists what is inside library objects, for the objects that the unit and name rows of
`evidence.tsv` cite:

| File | Source build |
|---|---|
| libobjects.tsv | UEFA Champions League 2004-2005 and FIFA Soccer 2005 |

It has a header row. A `section` row gives the size of one section of the object in each build (the
code first, then the data), and a `symbol` row the name and the size of one of its functions or
variables. The last column is MVP's address of the symbol where MVP has it. The objects of each
library stand in the maps in link order; the file is sorted by name.
