# Location and camera script holdouts

- `cLocationObject::Register` at `0x80150E90` reaches an `X` string at `0x805C5FD4`. A plain source literal matches the instructions, but the literal check reaches the entire existing grouped data symbol. No evidence establishes that the original source declared that byte as a separate shared array.
- `cBlendCameras::Register` at `0x80151CD4` originally matched the instructions but failed the literal audit when the target's empty string was grouped with the following diagnostic name. The verified boundary at `0x805C60FC` now lets the ordinary empty string pass the literal check.
- The source constructor for `cBlendCameras` at `0x80151C40` initializes the observed fields and the two embedded objects. ProDG schedules the `SetDuration` and `RollDamp` stores earlier than retail. The pinned comparison scores this form 94.27027%.
