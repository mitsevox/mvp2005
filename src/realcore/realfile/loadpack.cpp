// Both SN maps place the packed-file loader in loadpack.cpp.
// The ownership of the neighboring functions remains provisional.
#include "filesys.h"

#include "dolphin/os.h"
#include "realcore/realmem.h"

extern "C" {
void* FILE_loadsizez(const char* filename, int* size, int flags);
int unpacksizez(const void* source);
int unpackz(const void* source, void* destination);

// Loads and unpacks a compressed file, flushing the unpacked bytes for device use.
void* FILE_loadpackz(const char* filename, int flags) {
    int packedSize;
    void* file = FILE_loadsizez(filename, &packedSize, flags);
    if (!file) {
        return 0;
    }

    int unpackedSize = unpacksizez(file);
    if (packedSize && unpackedSize) {
        void* packed = gFileSysOpts.malloc(filename, packedSize, flags ^ 0x100);
        if (!packed) {
            gFileSysOpts.free(file);
            return 0;
        }
        MEM_copy(packed, file, packedSize);
        gFileSysOpts.free(file);
        file = gFileSysOpts.malloc(filename, unpackedSize, flags);
        if (file && !unpackz(packed, file)) {
            gFileSysOpts.free(file);
            file = 0;
        }
        gFileSysOpts.free(packed);
        DCFlushRange(file, unpackedSize);
        return file;
    }
    return file;
}
}
