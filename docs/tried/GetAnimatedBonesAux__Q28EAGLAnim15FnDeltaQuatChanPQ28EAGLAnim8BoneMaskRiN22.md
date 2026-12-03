# Quaternion delta bone selection

GV4E69-rev0, 0x803CD7F0, 61 instructions. The compressed channel count is an unsigned halfword. Four components form one quaternion, so the bone mask loop uses one quarter of that count and reads the offsets at map +0x0A.

Both division by four and an explicitly promoted right shift scored 96.72% in the pinned instruction trial. The compiler uses a logical shift and loads the count directly into its output register. Retail uses an arithmetic shift with a separate input register, which yields the same quotient for this unsigned source. The ordinary division scores 98.9344% in objdiff. The original body remains linked.
