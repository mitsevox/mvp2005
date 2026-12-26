// The linker keeps the template copies apart, in the pool of weak functions. The edges here are
// provisional at the case helper and the final text-rectangle wrapper, between fontcreate.cpp and
// fontdrawf.cpp.
#include "font.h"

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

// Draws text with its pen starting at (x, y). A newline goes back to x and down one line. A letter
// the font lacks is tried in the other case, then as character 0x7F. A driver that can draw many
// letters at once gets them 128 at a time, or puts them in drawlist when there is one.
template <class Char>
void FONT_drawtextx(FONT* font, float x, float y, const Char* text, void* drawlist) {
    FONTCHARBUF letters[128];
    float spacing = FONT_getstatef(font, FONTSTATE_SPACING);
    float startx = x;
    int count = 0;
    bool first = true;
    int previous = 0;
    if (FONTcurrentdriver->startdraw)
        FONTcurrentdriver->startdraw(font);
    float scalex = FONT_getstatef(font, FONTSTATE_SCALEX);
    float scaley = FONT_getstatef(font, FONTSTATE_SCALEY);
    while (*text) {
        int code = *text;
        const FONTCHAR* ch = FONT_getchar(font, code);
        if (!ch) {
            if (*text == '\n') {
                x = startx;
                y += (int)((font->descent + font->ascent) * scaley);
                previous = 0;
                text++;
                continue;
            }
            code = FONT_switchcase(code);
            if (code)
                ch = FONT_getchar(font, code);
            if (!ch) {
                code = 0x7F;
                ch = FONT_getchar(font, code);
            }
        }
        if (ch) {
            x += FONT_getkern(font, ch, previous) * scalex;
            if (FONTcurrentdriverext.drawmany) {
                letters[count].ch = ch;
                letters[count].x = x;
                letters[count].y = y;
                count++;
                if (count == 128) {
                    if (drawlist) {
                        FONTcurrentdriverext.drawlist_build(font, letters, count, drawlist, first);
                        first = false;
                    } else {
                        FONTcurrentdriverext.drawmany(font, letters, count);
                    }
                    count = 0;
                }
            } else {
                FONTcurrentdriver->draw(font, ch, x, y);
            }
            if (font->flags & FONTFLAG_LONGCHAR)
                x += ch->advancex * scalex;
            else
                x += ch->advancey * scalex;
            x += spacing;
            previous = code;
        }
        text++;
    }
    if (count) {
        if (drawlist)
            FONTcurrentdriverext.drawlist_build(font, letters, count, drawlist, first);
        else
            FONTcurrentdriverext.drawmany(font, letters, count);
    }
    if (FONTcurrentdriver->enddraw)
        FONTcurrentdriver->enddraw(font);
}

// Finds the box around text as it would be drawn at (0, 0). Each letter moves its picture by the
// letter's own offsets, so the box need not start at 0. Any of the four results can be left out.
template <class Char>
void FONT_getrectx(FONT* font, const Char* text, float* x, float* y, float* width, float* height) {
    float spacing = FONT_getstatef(font, FONTSTATE_SPACING);
    float scalex = FONT_getstatef(font, FONTSTATE_SCALEX);
    float scaley = FONT_getstatef(font, FONTSTATE_SCALEY);
    float penx = 0.0f;
    float peny = 0.0f;
    float left = 10000000.0f;
    float right = -10000000.0f;
    float top = 10000000.0f;
    float bottom = -10000000.0f;
    int previous = 0;
    while (*text) {
        int code = *text;
        const FONTCHAR* ch = FONT_getchar(font, code);
        if (!ch) {
            if (*text == '\n') {
                penx = 0.0f;
                peny += (int)((font->descent + font->ascent) * scaley);
                previous = 0;
                text++;
                continue;
            }
            code = FONT_switchcase(code);
            if (code)
                ch = FONT_getchar(font, code);
            if (!ch) {
                code = 0x7F;
                ch = FONT_getchar(font, code);
            }
        }
        if (ch) {
            penx += FONT_getkern(font, ch, previous) * scalex;
            float charx = penx + ch->xoffset * scalex;
            float chary = peny + ch->yoffset * scaley;
            if (!(charx >= left))
                left = charx;
            if (!(chary >= top))
                top = chary;
            float charright = charx + ch->width * scalex;
            float charbottom = chary + ch->height * scaley;
            if (!(charright <= right))
                right = charright;
            if (!(charbottom <= bottom))
                bottom = charbottom;
            if (font->flags & FONTFLAG_LONGCHAR)
                penx += ch->advancex * scalex;
            else
                penx += ch->advancey * scalex;
            penx += spacing;
            previous = code;
        }
        text++;
    }
    if (x)
        *x = !(right <= left) ? left : 0.0f;
    if (y)
        *y = !(bottom <= top) ? top : 0.0f;
    if (width)
        *width = !(right <= left) ? right - left : 0.0f;
    if (height)
        *height = !(bottom <= top) ? bottom - top : 0.0f;
}

// Draws narrow text directly without building a reusable draw list.
extern "C" void FONT_drawtexta(FONT* font, float x, float y, const char* text) {
    FONT_drawtextx(font, x, y, (const unsigned char*)text, 0);
}

// Draws 16-bit text directly without building a reusable draw list.
extern "C" void FONT_drawtext16(FONT* font, float x, float y, const unsigned short* text) {
    FONT_drawtextx(font, x, y, text, 0);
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
