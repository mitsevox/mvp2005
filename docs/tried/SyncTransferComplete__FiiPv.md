# SyncTransferComplete

GV4E69-rev0, `src/realcore/realfile/syncfile.cpp`, 0x803FEA38.
ProDG 3.9.3 with the existing RealCore flags.

- Ordinary descriptor fields reached 64.5% in the raw comparison (61 instructions against 63). ProDG reused the remaining count and reordered the reads and updates.
- Qualifying the four shared mutable scalars reached 96.349205% in objdiff and 93.7% in the raw comparison (63 instructions against 63). The remaining difference is the load order for the descriptor and indirect follow-up call.
- Qualifying the buffer pointer along with those scalars changed the pointer/load order and reached 88.9% in the raw comparison. Qualifying all fields also forced an extra operation-token load.
- Qualifying the two independently immutable inputs (file and priority) along with the four mutable scalars yielded a private exact trial. The file and priority have one setup write each, so the tracked source qualifies the four mutable scalars.
