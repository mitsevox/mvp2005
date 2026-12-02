#include "hlsfile.h"
#include "locatbig.h"

#include "dolphin/os.h"
#include "libc/string.h"
#include "realcore/realcodec/refpack.h"
#include "realcore/realmem.h"

#include "filesys.h"

extern "C" {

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

// Identifies the archive format from its header signature.
int BIG_typeofheader(const void* header) {
    const unsigned char* bytes = static_cast<const unsigned char*>(header);
    unsigned int first = bytes[0];
    unsigned int second = bytes[1];
    unsigned int third = bytes[2];
    int type = 0;
    if (((first << 24) | (second << 16) | (third << 8)) == 0x42494700) {
        type = 3;
    } else if (((first << 8) | second) == 0xC0FB) {
        type = 1;
    }
    return type;
}

// Reads the size of the directory header for the detected archive format.
int BIG_sizeofheader(const void* header) {
    const unsigned char* bytes = static_cast<const unsigned char*>(header);
    int size = 0;
    switch (BIG_typeofheader(header)) {
        case 3: {
            const unsigned char* sizeBytes = bytes + 12;
            size = (static_cast<unsigned int>(sizeBytes[0]) << 24) |
                   (sizeBytes[1] << 16) | (sizeBytes[2] << 8) | sizeBytes[3];
            break;
        }
        case 1:
            size = ((bytes[2] << 8) | bytes[3]) + 4;
            break;
    }
    return size;
}

// Finds an archive entry for the file queue with no saved directory position.
const char* BIG_findforfilesys(const void* header, const char* filename, int index, int* offset, int* size) {
    return BIG_findentry(header, filename, index, offset, size, 0, 0);
}

// Finds an archive entry by name or index from the start of the directory.
const char* BIG_find(const void* header, const char* filename, int index, int* offset, int* size) {
    return BIG_findentry(header, filename, index, offset, size, 0, 0);
}

// Returns the offset from the archive header to a named entry, or zero if absent.
int BIG_entryoffset(const void* header, const char* filename) {
    int offset = 0;
    if (filename) {
        BIG_findwithposition(header, filename, 0, &offset, 0, 0, 0);
    }
    return offset;
}

// Returns a pointer to a named entry in a loaded archive, or null if absent.
const void* BIG_entrydata(const void* header, const char* filename) {
    const void* data = 0;
    int offset = BIG_entryoffset(header, filename);
    if (offset) {
        data = static_cast<const unsigned char*>(header) + offset;
    }
    return data;
}

// Reads the number of entries stored in the archive directory.
int BIG_entrycount(const void* header) {
    const unsigned char* bytes = static_cast<const unsigned char*>(header);
    int count = 0;
    switch (BIG_typeofheader(header)) {
        case 1:
            count = (bytes[4] << 8) | bytes[5];
            break;
        case 3: {
            const unsigned char* countBytes = bytes + 8;
            count = (static_cast<unsigned int>(countBytes[0]) << 24) |
                    (countBytes[1] << 16) | (countBytes[2] << 8) | countBytes[3];
            break;
        }
    }
    return count;
}

// Copies the indexed entry name, clearing the destination if the entry is absent.
char* BIG_entryname(const void* header, int index, char* destination) {
    const char* filename = BIG_findwithposition(header, 0, index, 0, 0, 0, 0);
    if (filename) {
        strcpy(destination, filename);
        return destination;
    }
    destination[0] = '\0';
    return 0;
}

// Identifies the format before traversal of the archive directory.
int BIG_typeofdirectory(const void* header) {
    const unsigned char* bytes = static_cast<const unsigned char*>(header);
    unsigned int first = bytes[0];
    unsigned int second = bytes[1];
    unsigned int third = bytes[2];
    int type = 0;
    if (((first << 24) | (second << 16) | (third << 8)) == 0x42494700) {
        type = 3;
    } else if (((first << 8) | second) == 0xC0FB) {
        type = 1;
    }
    return type;
}

// Reads the size up to the end of the archive directory and its debug trailer.
int BIG_sizeofdirectory(const void* header) {
    const unsigned char* bytes = static_cast<const unsigned char*>(header);
    int size = 0;
    switch (BIG_typeofdirectory(header)) {
        case 3: {
            const unsigned char* sizeBytes = bytes + 12;
            size = (static_cast<unsigned int>(sizeBytes[0]) << 24) |
                   (sizeBytes[1] << 16) | (sizeBytes[2] << 8) | sizeBytes[3];
            break;
        }
        case 1:
            size = ((bytes[2] << 8) | bytes[3]) + 4;
            break;
    }
    return size;
}

}
