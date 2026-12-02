// The fixed-entry portion of fontdraw.cpp. The template instantiations are
// earlier in .text. The edges here are provisional at the case helper and
// the final text-rectangle wrapper, between fontcreate.cpp and fontdrawf.cpp.
#include "font.h"

extern "C" {
    void fn_80364B54(FONT* font, float x, float y, const unsigned char* text, void* drawlist);
    void fn_80364F34(FONT* font, float x, float y, const unsigned short* text, void* drawlist);
}

template <class Char>
void FONT_getrectx(FONT* font, const Char* text, float* x, float* y, float* width, float* height);

// Supplies the opposite case of a Latin-1 letter when a font lacks the original glyph.
int FONT_switchcase(int code) {
    if (code >= 'A' && code <= 'Z') {
        return code + 0x20;
    }
    if (code >= 'a' && code <= 'z') {
        return code - 0x20;
    }
    if (code >= 0xC0 && code <= 0xD6) {
        return code + 0x20;
    }
    if (code >= 0xD8 && code <= 0xDE) {
        return code + 0x20;
    }
    if (code >= 0xE0 && code <= 0xF6) {
        return code - 0x20;
    }
    if (code >= 0xF8 && code <= 0xFE) {
        return code - 0x20;
    }
    return 0;
}

// Draws narrow text directly without building a reusable draw list.
extern "C" void FONT_drawtexta(FONT* font, float x, float y, const char* text) {
    fn_80364B54(font, x, y, (const unsigned char*)text, 0);
}

// Draws 16-bit text directly without building a reusable draw list.
extern "C" void FONT_drawtext16(FONT* font, float x, float y, const unsigned short* text) {
    fn_80364F34(font, x, y, text, 0);
}

// Measures the rectangle occupied by narrow text, using the font's glyph metrics.
extern "C" void FONT_getrect8(FONT* font, const unsigned char* text, float* x, float* y, float* width,
                              float* height) {
    FONT_getrectx(font, text, x, y, width, height);
}

// Measures the rectangle occupied by 16-bit text, using the same glyph metrics.
extern "C" void FONT_getrect16(FONT* font, const unsigned short* text, float* x, float* y, float* width,
                               float* height) {
    FONT_getrectx(font, text, x, y, width, height);
}
