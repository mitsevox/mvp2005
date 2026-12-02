# SFILTER_createHPFFIR8

The creator installs the high-pass callback, clears the chain links and optional
cleanup callback, and initializes the eight-sample FIR history. The retail body
returns zero.

The direct field assignments in source compile to 21 instructions. The target
also has 21 instructions. The source gets 52.095238% in the objdiff report and
90.5% in the trial alignment. The two versions schedule the callback store and
the final byte clear differently.

| Trial on the SND profile | Instructions alike |
| --- | ---: |
| Move the callback among the word clears | 90.5% |
| Move the byte clear before the callback | 46.5% to 85.7% |
| Chain the zero assignments by field type | 46.5% to 85.7% |

The variants preserve the same initialized fields. The per-function trial
measures instruction alignment separately from the report's fuzzy score.
