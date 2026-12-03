#include "ustr.h"

// Writes a zero-terminated wide string using a wide format and its arguments.
void USTR_sprintf(unsigned short* destination, const unsigned short* format, ...) {
    va_list args;
    va_start(args, format);
    USTR_vsprintf(destination, format, args);
    va_end(args);
}
