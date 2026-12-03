# GCInterface::UpdateTaskWrite

GV4E69-rev0, `0x803F1AAC..0x803F1C34`, `src/realmemcard/Unk803F13A0.cpp`, pinned RealMemCard ProDG profile. The worker passes the queued descriptor, source and requested byte count to the driver, translates its result and marks a failed transfer. When requested, it publishes the actual write count at reply `+0x60` before ending the task.

| Source form | Measured result |
| --- | --- |
| Shared inline status switch with direct returns and the common `SetTaskResult` helper | 98 instructions against 98, 76.53% strict agreement in the first pilot. |
| Assign a result in each switch arm and return it after the switch | 98 instructions against 98, 76.53% strict agreement in the first pilot. |
| Direct returns with the separately verified native write-count field at `+0x60` | 98 instructions against 98, 76.5% agreement in the final `trial.py` run. The retained build scores 91.16327% in objdiff. |

The first pilot reused the read reply at `+0x5C`. The retail store at `0x803F1BD4` instead targets the adjacent word, which the final code writes. The status tree and reply-store schedule still differ from retail. The original worker remains linked.
