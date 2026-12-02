// Both SN maps place the complete formatted text entry in fontdrawf.cpp.
// The start of the object remains provisional at the preceding wrappers.
#include "font.h"

#include <stdarg.h>
#include <stdio.h>

// Formats narrow text at the call site before drawing it at the supplied position.
// port: The formatted string must fit the 8192-byte buffer.
extern "C" void FONT_drawtextfa(FONT* font, float x, float y, const char* format, ...) {
    va_list arguments;
    char text[8192];
    va_start(arguments, format);
    vsprintf(text, format, arguments);
    va_end(arguments);
    FONT_drawtexta(font, x, y, text);
}
