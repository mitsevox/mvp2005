#ifndef REALGRAPH_FONT_H
#define REALGRAPH_FONT_H

// FONT is named in the SN maps for FONT_drawtextx. These routines use it by reference.
struct FONT;

// In progress. The resource callbacks follow the driver's drawing callbacks.
struct FontDriver {
    // The three drawing callback declarations remain unmodeled.
    char mPad00[0xC];
    void (*create)(FONT*);
    void (*destroy)(FONT*);
};

// In progress. The size prefix controls how much of the extension table is copied.
struct FontDriverExtensions {
    int size;
    // Extension callback signatures beyond the size word remain unmodeled.
    char mPad04[0x18];
};

extern FontDriver* FONTcurrentdriver;
extern FontDriverExtensions FONTcurrentdriverext;
extern FONT* FONTstand;
extern char FONTstandfile[];

extern "C" {
    FONT* FONT_create(FONT* font);
    void FONT_destroy(FONT* font);
    void FONT_drawtexta(FONT* font, float x, float y, const char* text);
}

#endif
