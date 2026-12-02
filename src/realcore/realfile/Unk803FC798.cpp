#include "locatbig.h"

extern "C" {

// Finds an archive entry, optionally continuing from a saved directory position.
const char* BIG_findwithposition(const void* header, const char* filename, int index,
                                 int* offset, int* size, const unsigned char** position, int* positionIndex) {
    return BIG_findentry(header, filename, index, offset, size, position, positionIndex);
}

}
