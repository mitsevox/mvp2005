# cFEIngameSettings::ShowVisual (0x80112D90)

GV4E69-rev0, `src/common/frontend/screens/feingamesettings.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store
-ffast-math`.

- 99.3% in objdiff, 730 instructions against 731.
- The function looks up the lists "SG1" and "TL1" of one row after the other. The addresses of the two
  names are worked out once and kept, and the original works them out a second time in row 15, between
  the two names. Ours does so one name later.
- GCC 2.95 forgets what it knows after 1,000 instructions of a block (`cse_basic_block`). In ours
  "SG1" of row 15 is number 914 and "TL1" 931, so the original has some 70 to 86 more before that
  row, about five for each. They leave nothing behind in the code.
- Tried: the settings through GetSettings(), each value in a local, the list by GetChoices, by a
  macro and by one and two inline functions, locals inside of those.
