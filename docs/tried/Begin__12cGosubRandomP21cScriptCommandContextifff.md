# cGosubRandom::Begin

- Count the eight enabled choices, select within that count, clamp the optional one-based override, and look up the selected enabled entry. The pinned full comparison measures 95.208336%. The instruction trial emits 71 instructions against 72. The remaining difference is the register assignment and branch shape of the bounds clamp.
- Initialize the override to the upper bound and apply the lower bound only for an input at or below that limit. The pinned full comparison measures 91.666664%. Both bounds and the source-level choice agree, so the simpler first form remains in the comparison source.
