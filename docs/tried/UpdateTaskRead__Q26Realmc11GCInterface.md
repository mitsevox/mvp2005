# GCInterface::UpdateTaskRead

GV4E69-rev0, `0x803F1924..0x803F1AAC`, `src/realmemcard/Unk803F13A0.cpp`, pinned RealMemCard ProDG profile. The worker passes the queued descriptor, destination and requested byte count to the driver, translates its result and marks a failed transfer. When requested, it publishes the actual read count at reply `+0x5C` before ending the task.

| Source form | Measured result |
| --- | --- |
| Translate the driver result in a shared inline switch with direct returns, then use `SetTaskResult` for the formatted reply state | 98 instructions against 98, 76.53% strict agreement. The retained build scores 91.16327% in objdiff. |
| Assign the translated result in each switch arm, break, then return the result once | 98 instructions against 98, 76.53% strict agreement. |

The compiled switch first compares status 5. Retail starts with status 6 and uses a different comparison tree over the same ten outcomes. The source writes the read count and the same reply values, with a different instruction schedule for the stores. The original worker remains linked.
