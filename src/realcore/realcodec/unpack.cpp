#include "refpack.h"

extern "C" {

// Decodes the RefPack variants. The other recognized packing types are not built in and give zero.
int unpackz(const void* packed, void* destination) {
    const unsigned char* source = (const unsigned char*)packed;
    int size = 0;
    if (source[1] == 0xFB) {
        switch (source[0] & 0xFE) {
        case 0x10:
        case 0x90:
            size = REF_decode(destination, source, 0);
            break;
        case 0x18:
        case 0x1A:
        case 0x1C:
        case 0x1E:
        case 0x30:
        case 0x32:
        case 0x34:
        case 0x46:
        case 0x98:
        case 0x9A:
        case 0x9E:
        case 0xB0:
        case 0xB2:
        case 0xB4:
        case 0xC6:
            break;
        }
    }
    return size;
}

// Decompresses a packed file into caller-supplied storage.
int unpack(const void* source, void* destination) {
    return unpackz(source, destination);
}

// Reads the expanded length from a recognized compressed-file header.
int unpacksizez(const void* packed) {
    const unsigned char* source = (const unsigned char*)packed;
    unsigned int size = 0;
    if (source[1] == 0xFB) {
        switch (source[0] & 0xFE) {
        case 0x10:
        case 0x18:
        case 0x1A:
        case 0x1E:
        case 0x30:
        case 0x32:
        case 0x34:
        case 0x46: {
            const unsigned char* bytes = source + 2;
            size = (bytes[0] << 16) | (bytes[1] << 8) | bytes[2];
            break;
        }
        case 0x90:
        case 0x98:
        case 0x9A:
        case 0x9E:
        case 0xB0:
        case 0xB2:
        case 0xB4:
        case 0xC6: {
            const unsigned char* bytes = source + 2;
            size = ((unsigned int)bytes[0] << 24) | (bytes[1] << 16) |
                   (bytes[2] << 8) | bytes[3];
            break;
        }
        case 0xC0:
            break;
        }
    }
    return size;
}

// Gives the buffer size required to unpack a file with a recognized header.
int unpacksize(const void* source) {
    return unpacksizez(source);
}

}
