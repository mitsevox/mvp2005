# VP6 frame display header

Target `GV4E69-rev0`, `__9VP6_FRAMEUiUi` at `0x8038EC9C`. The retained form scores 99.916664% in objdiff with the existing ProDG 3.9.3 object profile.

- The same three format/link initializations in base and member initializers gave 99.916664% with a different store schedule. The retained constructor initializes the frame explicitly and passes the host context to SHAPE_create. The remaining instruction differences are the store schedule and related register ordering.
