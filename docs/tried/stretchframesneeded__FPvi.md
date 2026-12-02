# stretchframesneeded

Predicts how much new input the filter needs for the requested output using
temporary copies of its encoded splice pointer and timing error. The direct
loop scores 85.68493% in objdiff and produces 74 instructions versus 73 in
retail. Only a positive splice adds the extra source block, as shown by
the branch at `0x803B3018`. The surviving differences include the state and availability
registers, preserving the signed action across the loop and the compiler's
choice of a shared return block when the pending output already suffices.
