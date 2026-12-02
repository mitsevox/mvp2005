# Realmc::AllocateMemSize

GV4E69-rev0, `src/realmemcard/memcard_memvectors.cpp`, 0x803F6F50,
ProDG 3.9.3 with the existing memory-card profile.

- Two `EA::TagValuePair` records with alignment pointing to name produce
  the observed virtual allocator slot and tag values. This scores 18.137932%
  in objdiff (28 instructions against 29, 21.1% alike in trial.py). The
  compiled code begins constructing the tags before fetching the allocator,
  while the retail code resolves the virtual call alongside the tag stores.
