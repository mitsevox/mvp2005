# cPackedAssetBuffer::LoadSecondBlock

The source keeps the file load, byte-count output, copy to the second block, and release of the temporary file buffer. It matches 24 of 25 instructions in the normalized trial and measures 96.0% in objdiff. Retail clears the CR1 equality bit immediately before calling `memcpy`. The pinned compiler omits that instruction when using the canonical fixed-argument libc prototype. The source keeps that prototype and the unit remains NonMatching.
