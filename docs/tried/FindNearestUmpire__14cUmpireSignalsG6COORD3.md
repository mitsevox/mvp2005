# FindNearestUmpire

Target GV4E69-rev0, 0x801C0248 through 0x801C0334.

- Assigning all three offsets into a local coordinate measures 84.45763% in objdiff and produces 53 instructions against 59, 57.1% alike in trial.py.
- Aggregate initialization produced an extra memset and measured 72.71186% in objdiff, 46.0% in the trial. Computing only the two ground-plane offsets as scalar locals measured 18.7% in the trial.
- The remaining difference is how the compiler materializes and copies the three-component displacement. The selected form retains the full displacement, the horizontal squared distance, and the four-slot selection and tie handling.
