# unpackz

GV4E69-rev0, `src/realcore/realcodec/unpack.cpp`, 0x80401710.
ProDG 3.9.3 with the existing realcore flags.

- Testing the RefPack marker, reducing the type byte, and dispatching the two supported types gives 84.7% in objdiff (34 instructions against 40). GCC collapses no-op branches of the type decision tree earlier than the target.
- Additional case branches for known size-query tags still gave at most 64.86% in the raw instruction trials. The source keeps the observed tags and the target's zero result for unsupported types.
