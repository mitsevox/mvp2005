# SFILTER_timestretch

The candidate checks packet availability before pulling input, allocates float
scratch space when needed, runs the stretch and fills the unwritten output
with silence. It scores 99.62% in objdiff. The instruction trial has 80
instructions on both sides. Two argument save moves and the register
allocation for rounding the scratch count to a 64-frame block still differ.
Alternate input/output locals and equivalent block-rounding expressions
still reach at most 97.50% by instruction alignment.
