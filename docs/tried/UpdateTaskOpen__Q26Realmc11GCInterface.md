# GCInterface::UpdateTaskOpen

GV4E69-rev0, `0x803F1760..0x803F1874`, `src/realmemcard/Unk803F13A0.cpp`, pinned RealMemCard ProDG profile. The target initializes a local descriptor output, translates the driver's open result, ends the request, then returns the opened descriptor and filename when the reply flag is set.

| Source form | Measured result |
| --- | --- |
| Initialize the result to failure, switch on the driver result, and populate the common reply through `SetTaskResult` before writing the descriptor and filename | 70 instructions against 69, 74.82% strict agreement. The retained build scores 88.246376% in objdiff. |
| Write the common reply fields explicitly and snapshot the queued `FileInfo` before clearing the format arguments | 70 instructions against 69, 73.38% strict agreement. |

The pinned compiler emits separate equality checks for the two adjacent I/O and broken-card results. Retail uses the second status comparison and a less-than branch. The reply stores are also scheduled differently. The original worker remains linked.
