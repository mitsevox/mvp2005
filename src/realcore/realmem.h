// realmem.h: EA's realcore memory functions. MEM_copy is realsystem's memcopy.cpp
// (librealsystemz.a in the FIFA 2005 and UEFA CL 04-05 maps, at 0x803FFA60 in MVP); its name and
// signature are MEM_copy__FPvPCvi at that address in the hp and nfsmw maps. The file name is ours.
#ifndef REALMEM_H
#define REALMEM_H

// Copies size bytes from source to destination.
void MEM_copy(void* destination, const void* source, int size);

// Allocates a named block from the selected memory class.
extern "C" void* MEM_alloc(const char* name, int size, int memoryClass);
extern "C" void* MEM_allocsize(int size);
extern "C" void* MEM_allocalign(const char* name, int size, int alignment, int offset,
                                int memoryClass);
extern "C" void* MEM_allocz(const char* name, int size, int memoryClass);

// Releases an allocation and returns its status.
extern "C" int MEM_free(void* pointer);

extern "C" int MEM_totalunused(int memoryClass);
extern "C" int MEM_largestunused(int memoryClass);

// Prints every block of the memory class that is used by default.
void MEM_printdefaultclass();

// Returns the allocation size recorded for this payload.
int MEM_getblocksize(const void* pointer);

// Fills a byte range with the supplied word pattern, using its low bits for narrower stores.
extern "C" void MEM_fill(void* destination, unsigned int value, int size);

// Clears a byte range.
extern "C" void MEM_clear(void* destination, int size);

// Continues a CRC-16 over a byte range from the supplied initial state.
extern "C" unsigned short MEM_crc16(const void* data, int size, unsigned int crc);

// Computes a CRC-32 over the supplied bytes.
unsigned int MEM_crc32(const void* buffer, int length);
int MEM_validateclasses();

int MEMCLASS_findunused();
extern "C" int MEMCLASS_remove(int memoryClass);
extern "C" int MEMCLASS_create(int, const char*, void*, int, int, int, int, int, int, int);

#endif
