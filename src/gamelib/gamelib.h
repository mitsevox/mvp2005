// gamelib.h: EA library code the game code calls, not decompiled here (the functions declared
// below, from 0x80377428 up to 0x8037D768). The folder name is ours, after EA's libraries/gamelib
// paths in the binary (corelib/common/utils/tokenizer/tokenizedcommandfactory.cpp,
// animlib/offline/offlinetablemanager.cpp, animlib/animation/pathlist.cpp); that this code belongs
// to the same library is not shown. EA's header names and the names below are not in the binary;
// every name in this file is ours (evidence.tsv).
#ifndef GAMELIB_H
#define GAMELIB_H

// The memory heap game objects are allocated from. Its layout is unknown; code only passes it on.
class cMemHeap;

// The heap every game object is allocated from.
extern cMemHeap* gMainHeap;
extern cMemHeap* lbl_8061A5A8;

// Allocation from a heap: new (gMainHeap) T. size is in bytes.
void* operator new(unsigned int size, cMemHeap* heap);
void* operator new[](unsigned int size, cMemHeap* heap);

// EA's hash of a name, as type ids and name lookups use it: h = h * 33 + c from 5381. len 0 hashes
// up to the terminating zero.
unsigned int HashString(const char* str, int len);

// Splits the next token off the text at *str (*len chars): *token and *tokenLen get the text up to
// sep or the end, *str and *len move past that text, and *str then steps over sep (*len does not).
void SplitToken(const char** str, int* len, char sep, const char** token, int* tokenLen);

// Copies the text up to a separator (or the end of size bytes) into output, at most capacity bytes
// with the terminator, and tells how many characters were copied.
extern "C" void fn_80378B68(const char* text, unsigned int size, char* output, int capacity,
                            const char* separator, unsigned int separatorLength, unsigned int* copied);

// Advances the cursor to a separator found within the supplied span.
void FindTokenSeparator(const char** str, unsigned int len, char sep);

// Scans for a carriage return, advances past the stopping point and updates the remaining span.
void SkipTextLine(const char** str, unsigned int* len);

// Counts the letters, digits and underscores at the start of the text.
int GetIdentifierLength(const char* str);

#endif
