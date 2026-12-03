# Flip DXT1 block

The target reads and writes the single selector word at +4 and reverses the four two-bit selectors in each byte. A word-wide mask-and-shift expression preserves that permutation but emits 22 instructions to the target's 42. Swapping the paired selector fields retains the target's 42-instruction extent and scores 69.52% in objdiff. The compiler uses an extra selector register, which moves some extracts ahead of the corresponding inserts. The original body remains linked.
