// Finds a file in a BIG archive.
#include "hlsfile.h"
#include "locatbig.h"
#include "dolphin/os.h"
#include "libc/string.h"
#include "realcore/realcodec/refpack.h"
#include "realcore/realmem.h"
#include "filesys.h"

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

// Reads the optional eight-byte debug trailer at the end of the archive directory.
int BIG_debuginfo(const void* header, int* version, unsigned int* label) {
    int debugSize = 0;
    const unsigned char* bytes = static_cast<const unsigned char*>(header);
    const unsigned char* end = bytes + BIG_sizeofdirectory(header);
    const unsigned char* trailer = end - 8;
    if (((trailer[0] >= 'A' && trailer[0] <= 'Z') || (trailer[0] >= 'a' && trailer[0] <= 'z')) &&
        static_cast<unsigned int>(trailer[1] - '0') <= 9 &&
        static_cast<unsigned int>(trailer[2] - '0') <= 9 &&
        static_cast<unsigned int>(trailer[3] - '0') <= 9) {
        debugSize = 8;
        if (version) {
            *version = (static_cast<char>(trailer[1]) - '0') * 100 +
                       (static_cast<char>(trailer[2]) - '0') * 10 +
                       (static_cast<char>(trailer[3]) - '0');
        }
        if (label) {
            const unsigned char* labelBytes = end - 4;
            *label = (static_cast<unsigned int>(labelBytes[0]) << 24) |
                     (labelBytes[1] << 16) | (labelBytes[2] << 8) | labelBytes[3];
        }
    }
    return debugSize;
}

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
