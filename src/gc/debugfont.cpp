// The font for what the game shows before any file is loaded. The file name is ours.
#include "realgraph/realfont/font.h"
#include "gc/platformruntime.h"

// The font is a static member of a class, which the compiler shows. The names are ours.
class cDebugFont {
public:
    static FONT* sFont;
};

FONT* cDebugFont::sFont;

// Set once the font is made. Nothing reads it.
int gDebugFontReady = 0;

// The font file that is built into the game.
unsigned char gDebugFontData[] __attribute__((aligned(32))) = {
#include "gc/debugfont.inc"
};

// Gives the letters that are built into the game, for text before any file is loaded.
FONT* GetDebugFontData()
{
    return (FONT*)gDebugFontData;
}

// Gives the font made from those letters.
FONT* GetDebugFont()
{
    return cDebugFont::sFont;
}

// Makes the font for the text that the game shows before any file is loaded.
void CreateDebugFont()
{
    cDebugFont::sFont = FONT_create((FONT*)gDebugFontData);
    FONT_setdepth(cDebugFont::sFont, 0.0f);
    gDebugFontReady = 1;
}
