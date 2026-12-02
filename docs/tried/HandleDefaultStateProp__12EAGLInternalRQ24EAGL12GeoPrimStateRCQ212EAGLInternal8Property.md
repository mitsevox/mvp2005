# EAGLInternal::HandleDefaultStateProp (GV4E69-rev0)

- A short-circuit conjunction for the property test emitted 265 instructions against 266, with 73.8% instruction similarity in the trial. GCC cleared the result before testing the argument count and removed the separate false arm. An explicit count guard restored the target sequences.
- This guard and a packed-colour constructor argument score 99.98496% in objdiff. Both instructions streams contain 266 words. Four instructions differ because the parsed integer and its packed-colour temporary occupy exchanged stack slots. Naming the temporary and outlining hexadecimal parsing in a scratch helper retained those differences.
- Constructing a zero colour before parsing added an initialization store and changed preserved registers, with 269 instructions and 68.4% instruction similarity. Scanning into the colour field likewise failed, with 267 instructions and 67.5% similarity.
