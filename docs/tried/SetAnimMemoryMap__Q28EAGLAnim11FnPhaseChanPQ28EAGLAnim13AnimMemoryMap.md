# FnPhaseChan::SetAnimMemoryMap

GV4E69-rev0 at 0x803CFC3C, 0x70 bytes. Binding a stride track sets the active map, clears one playback halfword, copies the start frame and a flag, and takes the number of frames between two angles from the map's flags.

- Writing mFramesPerAngle in each branch and using logical negation for the low flag bit produced 64.3% instruction similarity. The compiler shared the first branch's return rather than using a single final store.
- Choosing the number first and storing it once gives the retail branch and store order. Logical negation, a comparison with zero, low-bit complement, subtraction from one and a conditional result all scored 96.4% in the instruction trial. ProDG inverts the low bit before cutting off the other bits. Retail isolates it first.

The comparison-with-zero form scored 92.85714% in the full objdiff report. Extracting the low bit as a bool before negating it gives all 28 instructions and a 100% objdiff result. The phase track keeps its original assembly linked.
