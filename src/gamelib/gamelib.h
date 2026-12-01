// gamelib.h: EA library code the game code calls, not decompiled here (the functions declared
// below, 0x80377408..0x8037D764). The folder name is ours, after EA's one libraries/gamelib path in
// the binary (animlib/animation/pathlist.cpp); that this code belongs to the same library is not
// shown. EA's header names and the names below are not in the binary; every name in this file is
// ours (evidence.tsv).
#ifndef GAMELIB_H
#define GAMELIB_H

// The memory heap game objects are allocated from. Its layout is unknown; code only passes it on.
class cMemHeap;

// The heap every game object is allocated from.
extern cMemHeap* gMainHeap;

// Allocation from a heap: new (gMainHeap) T. size is in bytes.
void* operator new(unsigned int size, cMemHeap* heap);
void* operator new[](unsigned int size, cMemHeap* heap);

// EA's hash of a name, as type ids and name lookups use it: h = h * 33 + c from 5381. len 0 hashes
// up to the terminating zero.
unsigned int HashString(const char* str, int len);

// Frames since the last update (1 at 60 Hz); timers count down by gFrameStep / 60 seconds.
extern int gFrameStep;

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

#endif
