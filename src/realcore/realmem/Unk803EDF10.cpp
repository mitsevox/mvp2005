#include "memalloc.h"

#include <dolphin/os/OSAlloc.h>
#include <stdio.h>

#include "realcore/realsystem/printstr.h"

typedef void (*MEMPRINT)(const char*, ...);

void MEM_dumpclass(int memoryClass, const char* format, MEMPRINT print);

// Sends one formatted heap diagnostic to the memory print channel.
void MEM_printblockline(const char* format, ...) {
    va_list args;
    char line[512];
    va_start(args, format);
    vsprintf(line, format, args);
    va_end(args);
    PRINT_printf(2, line);
}

// Prints a heap's block information using the regular diagnostic columns.
void MEM_printclass(int memoryClass) {
    MEM_dumpclass(memoryClass, "%-34.34s %08lx %11lu %11lu %04x %04x %3s %s", MEM_printblockline);
}

// Prints block information for the currently selected memory class.
void MEM_printdefaultclass() {
    MEM_printclass(mb_default);
}

const char* MEM_getblockname(const void* pointer);
const char* MEM_getblocktrailertext(const void* pointer);

extern const char* const lbl_8060E098[];
extern const char lbl_8060E054[];

// Reports each heap block with its guard status and totals the free space.
void MEM_dumpclass(int memoryClass, const char* format, MEMPRINT print) {
    long freeBytes = 0;
    unsigned int crc = 0;
    print("Name                                Address        Size      Actual Type  CRC Sentinel\n");
    print("--------------------------------------------------------------------------------------\n");
    MEMCLASS* heap = memclass[memoryClass & 63];
    if (!heap) {
        print("Not initialized\n");
    } else {
        for (MEMBLOCK* block = heap->first; block; block = block->next) {
            const void* payload = block + 1;
            const char* name = MEM_getblockname(payload);
            if (!name) {
                name = lbl_8060E054;
            }
            const char* trailer = MEM_getblocktrailertext(payload);
            if (!trailer) {
                trailer = lbl_8060E054;
            }
            if (block->classFlags & 0x4000) {
                int size = block->size;
                if (size > (int)sizeof(MEMBLOCK) && !(block->classFlags & 0x8000)) {
                    crc = MEM_crc16((MEMFREE*)block + 1, size - sizeof(MEMFREE), 0xfbea);
                }
                freeBytes += size;
                const char* status = lbl_8060E098[checksentinel(block)];
                print(format, "   SPACE ", (unsigned long)payload, (unsigned long)size,
                      (unsigned long)((char*)block->next - (char*)block), block->classFlags,
                      crc, status, lbl_8060E054);
            } else {
                crc = 0;
                if (block->size && !(block->classFlags & 0x8000)) {
                    crc = MEM_crc16(payload, block->size, 0xfbea);
                }
                const char* status = lbl_8060E098[checksentinel(block)];
                print(format, name, (unsigned long)payload, (unsigned long)block->size,
                      (unsigned long)((char*)block->next - (char*)block), block->classFlags,
                      crc, status, trailer);
            }
            print("\n");
        }
        print("\nTOTAL FREE MEMORY: %ld ($%08lx)\n", freeBytes, (unsigned long)freeBytes);
        print("--------------------------------------------------------------------------------------\n");
    }
}

// Removes duplicate heap registrations before releasing their arenas in reverse slot order.
void MEM_exit() {
    int memoryClass;
    for (memoryClass = 0; memoryClass < 64; ++memoryClass) {
        for (int alias = 0; alias < 64; ++alias) {
            if (memoryClass != alias && memclass[memoryClass] == memclass[alias] &&
                memclass[memoryClass]) {
                memclass[alias] = 0;
            }
        }
    }
    for (memoryClass = 62; memoryClass >= 0; --memoryClass) {
        if (memclass[memoryClass]) {
            void* arena = memclass[memoryClass]->arena;
            MEMCLASS_remove(memoryClass);
            if (arena) {
                OSFree(arena);
            }
            memclass[memoryClass] = 0;
        }
    }
}

// Reads the size field of the allocation's block header.
int MEM_getblocksize(const void* pointer) {
    return (((const MEMBLOCK*)pointer) - 1)->size;
}

// This build supplies no name for the allocated block.
const char* MEM_getblockname(const void*) {
    return 0;
}

// Reads the optional diagnostic string pointer from the block trailer.
const char* MEM_getblocktrailertext(const void* pointer) {
    const MEMBLOCK* block = ((const MEMBLOCK*)pointer) - 1;
    const char* text = 0;
    if (block->classFlags & 0x800) {
        const char* trailer = (const char*)pointer + block->size;
        text = *(const char* const*)(trailer + sizeof(void*));
    }
    return text;
}
