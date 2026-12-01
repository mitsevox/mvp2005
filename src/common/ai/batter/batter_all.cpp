// batter_all.cpp: the batter object as EA built it, one translation unit that includes EA's
// batter source files in turn. The name is ours: EA's name for it is not in the binary.
// EA's files are known from their asserts' __FILE__ paths, batterai.cpp then batteraicpu.cpp
// (docs/filemap.md "The gameplay objects"). Files not yet written in C are left out, so the unit
// stays unlinked until every file is here.
// Extent: .text from 0x801C19B4, after the static-init function that ends the object before
// (0x801C1988), to 0x801D9774, the end of this object's own static initializer (0x801D9748).
#include "common/ai/batter/batterai.cpp"
#include "common/ai/batter/batteraicpu.cpp"
