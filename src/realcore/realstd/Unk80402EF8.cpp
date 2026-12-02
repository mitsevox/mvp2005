#include "ustr.h"

#include <stdio.h>

// Widens individual bytes and decodes the hexadecimal escapes used in string data.
extern "C" void USTR_decodehex(unsigned short* destination, const unsigned char* source) {
    while (*source) {
        int escaped = 0;
        int code = 0;
        if (source[0] == '\\' && source[1] == 'x') {
            escaped = 1;
            const unsigned char* digit = source + 2;
            for (int i = 0; i < 4 && *digit && escaped; ++i, ++digit) {
                int value = *digit;
                if (value >= '0' && value <= '9') {
                    value -= '0';
                } else if (value >= 'a' && value <= 'f') {
                    value -= 'a' - 10;
                } else {
                    escaped = 0;
                    break;
                }
                code = (code << 4) + value;
            }
        }
        if (escaped) {
            *destination++ = code;
            // port: A recognized escape consumes six bytes even if a zero ends its digits early.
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
