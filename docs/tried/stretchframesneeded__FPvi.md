# stretchframesneeded

Predicts how much new input the filter needs for the requested output using
temporary copies of its encoded splice pointer and timing error. The direct
loop scores 85.62% in objdiff and produced 74 instructions versus 73 in the
first trial. The surviving differences include the state and availability
registers, preserving the signed action across the loop and the compiler's
choice of a shared return block when the pending output already suffices.
