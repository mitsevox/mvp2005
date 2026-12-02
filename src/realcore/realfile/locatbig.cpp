#include "locatbig.h"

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
