# Location and camera script holdouts

- `cLocationObject::Register` at `0x80150E90` reaches an `X` string at `0x805C5FD4`. A plain source literal matches the instructions, but the literal check reaches the entire existing grouped data symbol. No evidence establishes that the original source declared that byte as a separate shared array.
- `cBlendCameras::Register` at `0x80151CD4` likewise matches the instructions with ordinary empty strings, but the target accesses the leading NUL of the grouped symbol at `0x805C60F8`. Both registration bodies remain retail with their existing data extents.
- The source constructor for `cBlendCameras` at `0x80151C40` initializes the observed fields and the two embedded objects. ProDG schedules the `SetDuration` and `RollDamp` stores earlier than retail. The pinned comparison scores this form 94.27027%.
