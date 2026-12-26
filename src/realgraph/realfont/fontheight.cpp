#include "font.h"

// Returns the font's vertical advance between lines.
extern "C" int FONT_getheight(const FONT* font) {
    return font->states[1];
}
