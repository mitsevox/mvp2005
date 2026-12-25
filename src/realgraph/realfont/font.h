#ifndef REALGRAPH_FONT_H
#define REALGRAPH_FONT_H

// Retail libmatd.a DWARF, InstanceCrowd.o .debug 0xCC28.
struct FONT {
    unsigned int signature;
    unsigned int size;
    unsigned short version;
    unsigned short num;
    int flags;
    signed char centerx;
    signed char centery;
    unsigned char ascent;
    unsigned char descent;
    int chartbl;
    int kerntbl;
    int shape;
    int states[24];
};

// Retail libmatd.a DWARF, InstanceCrowd.o .debug 0xC973.
struct FONTCHAR {
    unsigned short index;
    unsigned char width;
    unsigned char height;
    unsigned short u;
    unsigned short v;
    signed char advancey;
    signed char xoffset;
    signed char yoffset;
    unsigned char numkern;
    unsigned short kernindex;
    short advancex;
};

// Retail libmatd.a DWARF, InstanceCrowd.o .debug 0x27674.
struct FONTKERN {
    unsigned short previouscode;
    signed char kernvalue;
    unsigned char code;
};

// Retail libmatd.a DWARF, InstanceCrowd.o .debug 0x27CA2.
struct FONTCHARBUF {
    const FONTCHAR* ch;
    float x;
    float y;
};

// Retail libmatd.a DWARF, InstanceCrowd.o .debug 0x2778E.
struct FONTDRIVER {
    void (*draw)(FONT*, const FONTCHAR*, float, float);
    void (*startdraw)(FONT*);
    void (*enddraw)(FONT*);
    void (*createfont)(FONT*);
    void (*destroyfont)(FONT*);
};

// Retail libmatd.a DWARF, InstanceCrowd.o .debug 0x27941.
struct FONTDRIVEREXT {
    int size;
    void (*drawmany)(FONT*, FONTCHARBUF*, int);
    int (*drawlist_getsize)(int);
    void (*drawlist_build)(FONT*, FONTCHARBUF*, int, void*, bool);
    bool (*drawlist_setstate)(void*, int, unsigned int);
    bool (*drawlist_setstatef)(void*, int, float);
    void (*drawlist_draw)(void*, float, float);
};

extern FONTDRIVER* FONTcurrentdriver;
extern FONTDRIVEREXT FONTcurrentdriverext;
extern FONT* FONTstand;
extern char FONTstandfile[];

extern "C" {
    FONT* FONT_create(FONT* font);
    void FONT_destroy(FONT* font);
    void FONT_drawtexta(FONT* font, float x, float y, const char* text);
    void FONT_drawtext16(FONT* font, float x, float y, const unsigned short* text);
    void FONT_getrect8(FONT* font, const unsigned char* text, float* x, float* y, float* width,
                       float* height);
    void FONT_drawtextfa(FONT* font, float x, float y, const char* format, ...);
    int FONT_getkern(const FONT* font, const FONTCHAR* ch, int previouscode);
    int FONT_getlineadvance(const FONT* font);
    void FONT_getrect16(FONT* font, const unsigned short* text, float* x, float* y, float* width,
                        float* height);
    const void* FONT_bsearch(int code, const void* table, int count, int stride);
}

// The picture of a letter. In most fonts the letters stand in the order of their codes from the
// space on, so it is looked for there first.
inline const FONTCHAR* FONT_getchar(const FONT* font, int code) {
    const char* table = (const char*)font + font->chartbl;
    int stride = font->flags & 0x40000 ? 16 : 12;
    int index = code - ' ';
    if (index < font->num) {
        const FONTCHAR* ch = (const FONTCHAR*)(table + index * stride);
        if (ch->index == code)
            return ch;
    }
    return (const FONTCHAR*)FONT_bsearch(code, table, font->num, stride);
}

// How deep in the picture the text is drawn.
inline void FONT_setdepth(FONT* font, float depth) {
    *(float*)&font->states[2] = depth;
}

// How large the text is drawn, in each direction.
inline float FONT_getscalex(const FONT* font) {
    return ((const float*)font->states)[6];
}

inline float FONT_getscaley(const FONT* font) {
    return ((const float*)font->states)[7];
}

inline void FONT_setscalex(FONT* font, float scale) {
    ((float*)font->states)[6] = scale;
}

inline void FONT_setscaley(FONT* font, float scale) {
    ((float*)font->states)[7] = scale;
}

// How far the next letter is from this one.
inline int FONT_getadvance(const FONT* font, const FONTCHAR* ch) {
    return font->flags & 0x40000 ? ch->advancex : ch->advancey;
}

#endif
