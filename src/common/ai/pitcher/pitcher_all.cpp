// pitcher_all.cpp: the pitcher's AI as EA built it, one translation unit that includes each of its
// source files in turn. The name is ours: EA's name for it is not in the binary. EA's files are
// known from their __FILE__ paths and follow here in .rodata order: pitcherai, pitcheraicpu
// (docs/filemap.md "The gameplay objects"). Files not yet written in C are left out, so the unit
// stays unlinked until every file is here.
// Extent: .text from 0x8022E680 to 0x8023BD88, between two static-initializer ends.
#include "common/ai/pitcher/pitcherai.cpp"
#include "common/ai/pitcher/pitcheraicpu.cpp"
