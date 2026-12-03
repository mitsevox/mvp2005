# Picture-in-picture command constructor

Target `0x80155D58` in the script unity object. The constructor clears all four configured fields. The target schedules the store to viewport offset `+0x0C` before the derived vtable, then clears offsets `+0x04`, `+0x08`, and `+0x10`.

| Source form | ProDG instruction comparison |
| --- | --- |
| Clear visibility and the three names in member order | 90.9% |
| Use a member-order initializer list | 90.9% |
| Clear all three names together | 90.9% |
| Clear the viewport pair together before the script name | 90.9% |
| Clear the script name before the viewport pair | 90.9% |
| Initialize visibility and the script selector in the initializer list, then clear the viewport pair in the body | 95.5% |
| Clear visibility and the main viewport, then clear the nested script name and its viewport | 100% |

The last form matches all 22 target instructions and the whole-unit objdiff.
