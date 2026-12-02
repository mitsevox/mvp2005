// The two SN maps place FONT_getkern at the end of fontkern.cpp. The start
// remains provisional at the first lookup routine after FONT_init.
#include "font.h"

// Finds the adjustment for the preceding code in a glyph's own records.
const FONTKERN* FONT_findkern16(int count, const FONTKERN* kern, int previouscode) {
    for (int i = 0; i < count; ++i) {
        const FONTKERN* entry = &kern[i];
        if (entry->previouscode == previouscode) {
            return entry;
        }
    }
    return 0;
}

// Finds a pair in the font-wide table, where the records carry both codes.
const FONTKERN* FONT_findkern12(int count, const FONTKERN* kern, int previouscode, int code) {
    for (int i = 0; i < count; ++i) {
        const FONTKERN* entry = &kern[i];
        if (entry->previouscode == previouscode && entry->code == code) {
            return entry;
        }
    }
    return 0;
}

// Adjusts the spacing before a glyph, defaulting to zero for pairs absent from the font.
extern "C" int FONT_getkern(const FONT* font, const FONTCHAR* ch, int previouscode) {
    int adjustment = 0;
    if (ch->numkern) {
        const FONTKERN* kern;
        if (font->flags & 0x40000) {
            const char* table = (const char*)font + font->kerntbl;
            unsigned int offset = sizeof(int) + ch->kernindex * sizeof(FONTKERN);
            kern = FONT_findkern16(ch->numkern, (const FONTKERN*)(table + offset), previouscode);
        } else {
            const int* table = (const int*)((const char*)font + font->kerntbl);
            kern = FONT_findkern12(*table, (const FONTKERN*)(table + 1), previouscode, ch->index);
        }
        if (kern) {
            adjustment = kern->kernvalue;
        }
    }
    return adjustment;
}
