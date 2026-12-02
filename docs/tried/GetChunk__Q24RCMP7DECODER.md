# RCMP::DECODER::GetChunk

Target `GV4E69-rev0` at `0x8038EA9C`. The stream callback receives a stack slot when the
decoder has no pending chunk. Otherwise the decoder clears its pending pointer and returns that
chunk.

| Source form | Measured objdiff |
| --- | --- |
| Assign a stack local inside the null or pending arm, then return it | 85.4% (retained) |
| Initialize from the pending member and clear it in the non-null arm before the callback arm | 39.8% |
| Return directly from the callback arm, then consume the pending pointer on the other path | 47.7% |

The remaining differences are the register used for the pending-chunk test, the saved receiver
copy before the callback, and where the two paths reload the stack slot.
