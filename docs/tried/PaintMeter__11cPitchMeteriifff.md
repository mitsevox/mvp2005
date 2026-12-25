# cPitchMeter::PaintMeter (0x802FAEFC)

GV4E69-rev0, `src/common/interface/pitchmeter.cpp`. ProDG 3.9.3, `-Os -G0 -ffloat-store -ffast-math`.
The figures say how much of the instructions is like the target, with ours of the target's.

- Fills the 256 colors of the pitching meter's picture. As committed 99.6%, 847 of 847 instructions:
  in two of the calls of `PaintPaletteBand` the instructions that load the arguments stand in another
  order.

| C++ form | GV4E69-rev0 |
| --- | --- |
| The colors passed by their names, without `cFloatColor(...)` around them | 81.1%, 763 instructions. |
| Only the colors of the two lines by their names | 92.7%, 830 instructions. |
| Only the two colors of fatigue by their names | 80.7%, 834 instructions. |
| `accuracyWidth` tested in place of `GetAccuracyWidth()` | 95.9%, 846 instructions. |
| `GetPerfectWidth()` kept in a local | 94.2%, 845 instructions. |
| `trail` as a float | 55.5%, 846 instructions. |
| `sAccuracyZoneVisible` read at each use | 94.8%, 847 instructions. |
| `part` by `?:` | 75.9%, 850 instructions. |
| Without `i >= first` in the first loop | 97.9%, 846 instructions. |
| `filled` in one step with MAX and MIN | 96.5%, 842 instructions. |
| `powerEdge` with MIN | 96.8%, 846 instructions. |
