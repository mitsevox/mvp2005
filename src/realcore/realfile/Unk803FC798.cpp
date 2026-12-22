#include "locatbig.h"

#include <string.h>

// Reads a big-endian number of up to four bytes.
static inline unsigned int ReadBigEndian(const unsigned char* bytes, int count) {
    if (count == 1) {
        return bytes[0];
    }
    if (count == 2) {
        return (bytes[0] << 8) | bytes[1];
    }
    if (count == 3) {
        return (bytes[0] << 16) | (bytes[1] << 8) | bytes[2];
    }
    if (count == 4) {
        return (bytes[0] << 24) | (bytes[1] << 16) | (bytes[2] << 8) | bytes[3];
    }
    return 0;
}

// Reads a big-endian number of up to eight bytes.
static inline unsigned long long ReadBigEndian64(const unsigned char* bytes, int count) {
    if (count <= 4) {
        return ReadBigEndian(bytes, count);
    }
    return ((unsigned long long)ReadBigEndian(bytes, count - 4) << 32) | ReadBigEndian(bytes + count - 4, 4);
}

extern "C" {

// Finds an archive entry by name, or by index when no name is given, and returns its name.
// position and positionIndex let a caller resume the search where the last one ended.
const char* BIG_findentry(const void* header, const char* filename, int index,
                          int* offset, int* size, const unsigned char** position, int* positionIndex) {
    const unsigned char* bytes = static_cast<const unsigned char*>(header);
    int entryIndex = -1;
    const unsigned char* entry = 0;

    if (positionIndex) {
        entryIndex = *positionIndex;
    }
    if (position) {
        entry = *position;
    }
    if (entryIndex <= 0 || index < entryIndex) {
        entryIndex = 0;
        entry = bytes + 16;
    }
    int offsetBytes = 4;
    int debugSize = BIG_debuginfo(header, 0, 0);
    int sizeBytes = 4;
    const unsigned char* end = bytes + BIG_sizeofdirectory(header) - debugSize;
    switch (BIG_typeofdirectory(header)) {
    case 3: {
        // The fourth letter of the header gives the width of an offset: a digit, or F for four.
        char width = static_cast<const char*>(header)[3];
        if (width == 'F') {
            offsetBytes = 4;
        } else {
            offsetBytes = width - '0';
        }
        sizeBytes = offsetBytes;
        if (offsetBytes > 4) {
            sizeBytes = 4;
        }
        break;
    }
    case 1:
        entry = bytes + 6;
        offsetBytes = 3;
        sizeBytes = 3;
        break;
    }
    if (filename) {
        int filenameLength = strlen(filename);
        while (entry < end) {
            const char* name = (const char*)(entry + offsetBytes + sizeBytes);
            int nameLength = strlen(name);
            if (nameLength == filenameLength && strcasecmp(name, filename) == 0) {
                if (offset) {
                    *offset = ReadBigEndian64(entry, offsetBytes);
                }
                if (size) {
                    *size = ReadBigEndian(entry + offsetBytes, sizeBytes);
                }
                if (position) {
                    *position = entry;
                }
                if (positionIndex) {
                    *positionIndex = entryIndex;
                }
                return name;
            }
            entry = (const unsigned char*)name + nameLength + 1;
            entryIndex++;
        }
    } else {
        while (entry < end) {
            const char* name = (const char*)(entry + offsetBytes + sizeBytes);
            if (entryIndex == index) {
                if (offset) {
                    *offset = ReadBigEndian64(entry, offsetBytes);
                }
                if (size) {
                    *size = ReadBigEndian(entry + offsetBytes, sizeBytes);
                }
                if (position) {
                    *position = entry;
                }
                if (positionIndex) {
                    *positionIndex = entryIndex;
                }
                return name;
            }
            entry = (const unsigned char*)name + strlen(name) + 1;
            entryIndex++;
        }
    }
    if (offset) {
        *offset = 0;
    }
    if (size) {
        *size = 0;
    }
    return 0;
}

// Finds an archive entry, optionally continuing from a saved directory position.
const char* BIG_findwithposition(const void* header, const char* filename, int index,
                                 int* offset, int* size, const unsigned char** position, int* positionIndex) {
    return BIG_findentry(header, filename, index, offset, size, position, positionIndex);
}

}
