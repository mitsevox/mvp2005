# openfile

GV4E69-rev0, `src/realcore/realfile/filedev.cpp`, 0x803FF058.
ProDG 3.9.3 with the existing RealCore flags.

- The host path strips a recognized prefix before slash conversion. Read-only paths without a host prefix use the DVD entry conversion and fast-open path. Keeping the backend calls and their cleanup in separate branches gives 87.8764% in objdiff (90 instructions against 89). The shared return path, frame and early prefix-table loads differ.
- Moving the result and device assignment to a common tail with an early DVD pointer gives 86.74157% in objdiff (89 instructions against 89). It changes which register carries the file pointer from the one the target preserves across the prefix scan.
- Walking the prefix table by pointer instead of an index uses a different end comparison and reached 60.7% in the raw instruction comparison for the common-tail form, against 69.7% for its index loop.
