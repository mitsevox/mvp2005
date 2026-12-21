#include "ustr.h"

#include <stdio.h>

// Widens a byte string, turning each \x escape and its four hexadecimal digits into one character.
// An escape always takes six bytes of the source, even when the string ends inside it.
extern "C" void USTR_decodehex(unsigned short* destination, const unsigned char* source) {
    while (*source) {
        int escaped = 0;
        int code = 0;
        if (source[0] == '\\' && source[1] == 'x') {
            escaped = 1;
            for (int i = 0; i < 4 && source[i + 2] && escaped; ++i) {
                int value;
                if (source[i + 2] >= '0' && source[i + 2] <= '9') {
                    value = source[i + 2] - '0';
                } else if (source[i + 2] >= 'a' && source[i + 2] <= 'f') {
                    value = source[i + 2] - 'a' + 10;
                } else {
                    escaped = 0;
                    break;
                }
                code = (code << 4) + value;
            }
        }
        if (escaped) {
            *destination++ = code;
            source += 6;
        } else {
            *destination++ = *source++;
        }
    }
    *destination = 0;
}

// Escapes wide values and preserves a literal backslash-x prefix by encoding its backslash.
extern "C" void USTR_strcpyW(char* destination, const unsigned short* source) {
    while (*source) {
        unsigned int character = *source;
        if (character > 0xff || (character == '\\' && source[1] == 'x')) {
            sprintf(destination, "\\x%04x", character);
            destination += 6;
        } else {
            *destination++ = (char)*source;
        }
        ++source;
    }
    *destination = 0;
}
