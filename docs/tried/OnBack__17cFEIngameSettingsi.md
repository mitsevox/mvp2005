# cFEIngameSettings::OnBack (0x8010FE70)

GV4E69-rev0, `src/common/frontend/screens/feingamesettings.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store
-ffast-math`.

- 97.8% in objdiff, 90 instructions against 90.
- The same difference as in cFEIGMiniSettings::OnBack (`OnBack__17cFEIGMiniSettingsi.md`), whose code
  is the same but for the class: the original puts the popup in r3 for `Set` two instructions later
  than ours. What was tried there holds here.
