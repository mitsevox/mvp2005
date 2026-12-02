# SFILTER_ft24_32

The target converts each float to an integer, clips to -32767 through 32767, writes the
integer sample, and returns the input count. The state and fifth argument are unused by
this converter. The supplied installer matches exactly.

With the configured SND profile, a direct lower/upper if-else clamp scores 88.541664%
in objdiff. The nested clamp with a lower default scores 89.166664% and is the form
in source. Both compile to 24 instructions. The remaining differences are the
selection branches and register allocation through the conversion, selection and store.
The target holds the index in r11 and starts the clip result at -32767 in r9.

Other shapes measured with `tools/match/trial.py`:

| Variant | Instructions alike |
| --- | ---: |
| Nested ternary, lower bound first | 37.5% |
| Nested ternary, upper bound first | 29.2% |
| Two stages, lower then upper | 34.8% |
| Two stages, upper then lower | 30.4% |
| Lower ternary then upper comparison against the original sample | 25.5% |
| Lower default, then an upper ternary | 54.2% |

Trial scores use the instruction alignment. Objdiff's fuzzy score also weights operands.
