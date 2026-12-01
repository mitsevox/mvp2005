// gamelib.h: what the game code calls in EA's gamelib support code (the unsplit code at about
// 0x80356000..0x8038B000, its path C:/mvp2004/libraries/gamelib/source/...). Declarations only:
// that code is not decompiled here. EA's header names and the names below are not in the binary;
// every name in this file is ours (evidence.tsv).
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

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

#endif
