// fielder_all.cpp: the fielders' AI as EA built it, one translation unit that includes each of its
// source files in turn. The name is ours: EA's name for it is not in the binary. EA's files are
// known from their __FILE__ paths and follow here in .rodata order: fieldergamecannon,
// fielderaiprivate, liveplayai, liveplaycatchball, liveplayenum, liveplaytasks (docs/filemap.md
// "The gameplay objects"). Some functions are not yet written in C++, so the unit stays unlinked.
// Extent: .text from 0x801D9774 to 0x8022E680, between two static-initializer ends. .data from
// 0x8061CC00, after the word at 0x8061CBF8 that the batter object's code reads (a pointer to
// "cBatterTunable"), to 0x8061D150, the first word the pitcher object's code reads.
#include "common/ai/fielder/fieldergamecannon.cpp"
#include "common/ai/fielder/fielderai.cpp"
#include "common/ai/fielder/fielderaiprivate.cpp"
#include "common/ai/fielder/liveplayai.cpp"
#include "common/ai/fielder/liveplaycatchball.cpp"
#include "common/ai/fielder/liveplayenum.cpp"
#include "common/ai/fielder/liveplaytasks.cpp"
