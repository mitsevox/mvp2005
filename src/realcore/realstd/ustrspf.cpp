// Prints into a string of wide characters.
#include "ustr.h"

// Writes a zero-terminated wide string using a wide format and an argument list. Floating-point
// directives are recognised but write nothing.
void USTR_vsprintf(unsigned short* destination, const unsigned short* format, va_list args) {
    unsigned short lowerDigits[20];
    USTR_frombytes(lowerDigits, (const unsigned char*)"0123456789abcdef");
    int length = 0;
    int character;
    unsigned short upperDigits[20];
    USTR_frombytes(upperDigits, (const unsigned char*)"0123456789ABCDEF");
    character = *format++;
    for (;;) {
        while (character && character != '%') {
            *destination++ = character;
            length++;
            character = *format++;
        }
        if (character == 0) {
            break;
        }
        character = *format++;

        int readingFlags = 1;
        int flags = 0;
        int width = 0;
        int precision = 6;
        int value;
        while (readingFlags) {
            switch (character) {
            case '-':
                flags |= USTR_LEFT;
                character = *format++;
                break;
            case '+':
                flags |= USTR_PLUS;
                character = *format++;
                break;
            case '0':
                flags |= USTR_ZEROPAD;
                character = *format++;
                break;
            case ' ':
                flags |= USTR_SPACE;
                character = *format++;
                break;
            case '#':
                flags |= USTR_PREFIX;
                character = *format++;
                break;
            default:
                readingFlags = 0;
                break;
            }
        }

        switch (character) {
        case '*':
            width = va_arg(args, int);
            character = *format++;
            break;
        case '1': case '2': case '3': case '4': case '5': case '6': case '7': case '8': case '9':
            width = 0;
            while (character >= '0' && character <= '9') {
                width = width * 10 + (character - '0');
                character = *format++;
            }
            break;
        }
        if (character == '.') {
            character = *format++;
            switch (character) {
            case '*':
                precision = va_arg(args, int);
                character = *format++;
                break;
            case '1': case '2': case '3': case '4': case '5': case '6': case '7': case '8': case '9':
                precision = 0;
                while (character >= '0' && character <= '9') {
                    precision = precision * 10 + (character - '0');
                    character = *format++;
                }
                break;
            }
        }

        switch (character) {
        case 'c': {
            unsigned short letter = va_arg(args, int);
            *destination++ = letter;
            length++;
            break;
        }
        case 'C': {
            char letter = va_arg(args, int);
            *destination++ = letter;
            length++;
            break;
        }
        case 'd':
        case 'i':
            value = va_arg(args, int);
            length += USTR_writenumber(&destination, value, 10, flags, width, precision,
                                       lowerDigits);
            break;
        case 'o':
            value = va_arg(args, int);
            flags |= USTR_UNSIGNED;
            length += USTR_writenumber(&destination, value, 8, flags, width,
                                       precision, lowerDigits);
            break;
        case 'u':
            value = va_arg(args, int);
            flags |= USTR_UNSIGNED;
            length += USTR_writenumber(&destination, value, 10, flags, width,
                                       precision, lowerDigits);
            break;
        case 'x':
        case 'X':
            value = va_arg(args, int);
            flags |= USTR_UNSIGNED;
            length += USTR_writenumber(&destination, value, 16, flags, width, precision,
                                       character == 'x' ? lowerDigits : upperDigits);
            break;
        case 'e':
        case 'E':
        case 'f':
        case 'g':
        case 'G':
            va_arg(args, double);
            break;
        case 'n':
            *va_arg(args, int*) = length;
            break;
        case 'p':
        case 'P':
            value = va_arg(args, int);
            flags |= USTR_UNSIGNED | USTR_ZEROPAD;
            length += USTR_writenumber(&destination, value, 16, flags, 8, precision,
                                       character == 'p' ? lowerDigits : upperDigits);
            break;
        case 's': {
            const unsigned short* text = va_arg(args, const unsigned short*);
            if (text) {
                int letter;
                while ((letter = *text++) != 0) {
                    *destination++ = letter;
                    length++;
                }
            } else {
                *destination++ = '(';
                *destination++ = 'n';
                *destination++ = 'u';
                *destination++ = 'l';
                *destination++ = 'l';
                *destination++ = ')';
                length += 6;
            }
            break;
        }
        case 'S': {
            const char* text = va_arg(args, const char*);
            if (text) {
                int letter;
                while ((letter = *text++) != 0) {
                    *destination++ = letter;
                    length++;
                }
            } else {
                *destination++ = '(';
                *destination++ = 'n';
                *destination++ = 'u';
                *destination++ = 'l';
                *destination++ = 'l';
                *destination++ = ')';
                length += 6;
            }
            break;
        }
        default:
            *destination++ = character;
            length++;
            break;
        }
        character = *format++;
    }
    *destination++ = 0;
}

// Writes a zero-terminated wide string using a wide format and its arguments.
void USTR_sprintf(unsigned short* destination, const unsigned short* format, ...) {
    va_list args;
    va_start(args, format);
    USTR_vsprintf(destination, format, args);
    va_end(args);
}
