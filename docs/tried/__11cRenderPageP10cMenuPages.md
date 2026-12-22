# cRenderPage's constructor (0x80338688)

Lays out the debug menu's page "Render". 529 instructions, as in the target, 99.2% alike in
trial.py and 99.84% in the report. The difference is in the lines that hand
`mDrawDefensiveAlignment` on to `gShowDefensiveStrategy` when there is an options file: the
target loads the options file, the value and the first argument of the next call into r3,
where ours uses r0 for the first two, and the two instructions that set up that call come in
the other order.

Tried (trial.py):

- the value in a `bool` local, declared with its value or set after: 99.2%
- the line through a pointer or a reference to it: 99.2%
- `lbl_80621580 != 0`, and an empty first branch with the store in the else: 99.2%
- an inline that sets the global: 99.2%
- one assignment with `?:`: 97.8%, 532 instructions
- `(int)mDrawDefensiveAlignment.GetValue() != 0`: 97.8%, 534 instructions
