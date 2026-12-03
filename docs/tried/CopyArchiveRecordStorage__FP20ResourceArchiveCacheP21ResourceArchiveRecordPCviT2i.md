# CopyArchiveRecordStorage

Target `GV4E69-rev0`, address `0x802BA274`.

- The first trial allocated and copied only when the record was empty. This compared at 92.1% in the normalized instruction trial. The branch at `0x802BA2A0` skips the two allocations and still reaches both copies, so that trial was discarded.
- The retained source allocates only for an empty record and copies both buffers. Both `memcpy` calls use the canonical C declaration. The pinned object report scores 94.871796%. The compiler omits the target condition-register clear at `0x802BA2E0` and `0x802BA2F4`, immediately before each copy. The original body stays linked.
