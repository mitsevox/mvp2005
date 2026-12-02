# Clamped tuning spread

`GV4E69-rev0`, 0x801A0AA8, the existing `ai_all` SN GCC 2.95 profile.

The retained source draws one uniform decision, samples a Gaussian pair using the retail
random path and line, and applies the absolute sample toward either limit. It measures
**89.868935%** with objdiff. The target preserves additional named endpoint temporaries across
the inlined draws, and its initial normalization retains a multiply by the upper limit.
The original inline declaration and placement from the target diagnostic remain unresolved.

| Source form | Trial result |
| --- | --- |
| Two reference outputs and independent signed branches | 89.868935% objdiff |
| Return a COORD2 sample pair by value | 199 of 206 target instructions, 48.4% normalized similarity |

Normalized instruction similarity comes from `tools/match/trial.py`.
