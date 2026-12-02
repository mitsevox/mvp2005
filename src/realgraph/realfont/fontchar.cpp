// Both SN maps place this complete search in fontchar.cpp. The preceding
// object's end remains provisional.
#include "font.h"

// Searches a sorted glyph table with a caller-supplied record size.
extern "C" const void* FONT_bsearch(int code, const void* table, int count, int stride) {
    const char* first = (const char*)table;
    while (count) {
        const char* middle = first + (count >> 1) * stride;
        const int difference = code - ((const FONTCHAR*)middle)->index;
        if (difference == 0) {
            return middle;
        }
        if (difference > 0) {
            first = middle + stride;
            --count;
        }
        count >>= 1;
    }
    return 0;
}
