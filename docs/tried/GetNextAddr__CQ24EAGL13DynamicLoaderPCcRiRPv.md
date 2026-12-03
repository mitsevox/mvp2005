# Next address by symbol type

GV4E69-rev0, 0x803E9A54. The loader resumes its type search at the caller's cursor, advances it through the match, and writes the data address on success. An exhausted search returns false and leaves the address output unchanged.

Forwarding to the existing GetNextSymbol shares the cursor and match behavior. The retained form emits 19 instructions to the target's 58 and scores **30.931%** in objdiff. Retail contains the scan in this body. Initializing the temporary name and address before calling GetNextSymbol emits 22 instructions. Moving both methods to a common inline scan can match GetNextAddr but changes the existing GetNextSymbol frame and aggregate-copy sequence, previously exact. Compiling GetNextSymbol itself inline suppresses its standalone symbol. The original body remains linked.
