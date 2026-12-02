# SFILTER_createLPFRC

The creator installs the low-pass callback and clears the previous output,
chain links and optional cleanup callback. The retail body returns zero.

The direct field assignments in source compile to 16 instructions, the same
count as the target. The source gets 74.25% in the objdiff report and 81.2%
in the trial alignment. The byte clear, float clear and callback assignment
appear in a different order.

| Trial on the SND profile | Instructions alike |
| --- | ---: |
| Move the callback among the word clears | 56.2% to 81.2% |
| Move the byte clear before the callback | 75.0% to 78.8% |
| Chain the zero assignments by field type | 66.7% to 75.0% |

The variants preserve the same initialized fields. The per-function trial
measures instruction alignment separately from the report's fuzzy score.
