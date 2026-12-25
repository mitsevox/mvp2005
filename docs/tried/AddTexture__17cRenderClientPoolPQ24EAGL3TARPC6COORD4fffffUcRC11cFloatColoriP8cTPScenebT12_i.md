# cRenderClientPool::AddTexture with a cFloatColor

Target GV4E69-rev0, 0x80318140 to 0x803181E4. It packs a colour of four floats into a word and passes
everything on to the AddTexture that takes the word (0x803181E4). The committed code has the target's 41
instructions, 90.2% alike (99.5% in objdiff). Percentages below are trial.py's.

Only two registers differ. The target keeps `alternate` in r23 and `scene` in r22 while it packs the
colour, and the committed code has them the other way round. GCC gives such registers out by how long a
value lives and then by the order of the parameters, so the parameters may stand in another order in EA's
source. The callers do not show it: floats and whole numbers are passed in registers that are counted
apart.

| Form | Result |
| --- | --- |
| The parameters in the order of the function it calls (committed) | 41 instructions, 90.2% |
| `const float angle`, as in the function it calls | 41 instructions, 90.2% |
| x, y, width, layer, colour, alternate, scene, height, angle and the rest | The registers of the target. Not used: only orders like this one match, with a whole number in the middle of the floats of the place, and nothing else speaks for one. |
