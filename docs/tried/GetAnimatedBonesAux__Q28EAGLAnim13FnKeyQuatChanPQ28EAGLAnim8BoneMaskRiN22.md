# Keyed quaternion bone selection

GV4E69-rev0, 0x803CDB60, 61 instructions. Each bone uses four entries in the compressed scalar channel count. The unsigned halfword count selects the length of the loop over the bone offsets at map +0x0E.

Both division by four and an explicitly promoted right shift scored 96.72% in the pinned instruction trial. The compiler uses a logical shift and loads the count directly into its output register. Retail uses an arithmetic shift with a separate input register, which yields the same quotient for this unsigned source. The ordinary division scores 98.9344% in objdiff. The original body remains linked.
