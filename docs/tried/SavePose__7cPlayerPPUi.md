# cPlayer::SavePose (0x80243508)

**95.0% (trial comparison; report 97.72%), 2026-12-22, player lane.** 272 instructions to 271. Only
the write of the header word differs: the target stores the stream pointer, writes the word through
the register it came in and stores the pointer moved on by 4. Ours reads the pointer back first.

| Source form | Normalized trial similarity |
| --- | ---: |
| `*out++ = header.mWord` (committed) | 95.0% |
| the write and the step as two statements, or through a second pointer | 95.0% |
| a union of pointer types for the stream | 95.0% |
| an inline function that writes a word | 93.9% to 95.9% |

The rest needed the header and the state as unions with their words (78% with the words built from
shifts), the position's height read through its own getter, and the look bits set in both branches.
