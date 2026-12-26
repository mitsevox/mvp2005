// Loads a file and unpacks it.
#include "hlsfile.h"
#include "locatbig.h"
#include "dolphin/os.h"
#include "libc/string.h"
#include "realcore/realcodec/refpack.h"
#include "realcore/realmem.h"
#include "filesys.h"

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

// Loads an optionally packed file into a newly allocated buffer.
void* FILE_loadpacked(const char* filename, int flags) {
    return FILE_loadpackz(filename, flags);
}

// Loads and unpacks data before copying up to the caller's requested byte count.
int FILE_loadpacksizeat(const char* filename, void* buffer, int size) {
    int fileSize;
    void* file = FILE_loadsizez(filename, &fileSize, 0x100);
    if (!file) {
        return 0;
    }
    int unpackedSize = unpacksizez(file);
    if (fileSize > 0 && unpackedSize > 0) {
        void* unpacked = gFileSysOpts.malloc(filename, unpackedSize, 0x100);
        if (unpacked && !unpackz(file, unpacked)) {
            gFileSysOpts.free(unpacked);
            unpacked = 0;
        }
        gFileSysOpts.free(file);
        if (!unpacked) {
            return 0;
        }
        fileSize = unpackedSize;
        file = unpacked;
    }
    if (size > 0 && fileSize > size) {
        fileSize = size;
    }
    MEM_copy(buffer, file, fileSize);
    gFileSysOpts.free(file);
    DCFlushRange(buffer, fileSize);
    return fileSize;
}

// Loads an optionally packed file into a caller-owned buffer.
int FILE_loadpackedat(const char* filename, void* buffer, int size) {
    return FILE_loadpacksizeat(filename, buffer, size);
}
