#ifndef REALSTD_USTR_H
#define REALSTD_USTR_H

#include <stdarg.h>

// How a format directive asks for a number to be written.
enum USTR_FORMATFLAG {
    USTR_PLUS = 0x01,     // '+': show the sign of a positive number.
    USTR_PREFIX = 0x02,   // '#': start octal with 0 and hexadecimal with 0x.
    USTR_SPACE = 0x04,    // ' ': leave a space where a minus sign would go.
    USTR_ZEROPAD = 0x08,  // '0': pad with zeros.
    USTR_LEFT = 0x10,     // '-': pad on the right.
    USTR_UNSIGNED = 0x20, // The value has no sign.
};

extern "C" {
void USTR_decodehex(unsigned short* destination, const unsigned char* source);
void USTR_strcpyW(char* destination, const unsigned short* source);
int USTR_strlen(const unsigned short* text);
int USTR_findchar(const unsigned short* text, int character);
int USTR_strcmp(const unsigned short* left, const unsigned short* right);
int USTR_strncmp(const unsigned short* left, const unsigned short* right, int limit);
void USTR_strcpy(unsigned short* destination, const unsigned short* source);
void USTR_strncpy(unsigned short* destination, const unsigned short* source, int limit);
void USTR_frombytes(unsigned short* destination, const unsigned char* source);
void USTR_substitute(unsigned short* destination, const unsigned short* format,
                     const unsigned short* first);
void USTR_substitute2(unsigned short* destination, const unsigned short* format,
                      const unsigned short* first, const unsigned short* second);
unsigned short* USTR_writeunsigned(unsigned short* end, unsigned int value, unsigned int radix,
                                   const unsigned short* digits);
unsigned short* USTR_writeabs(unsigned short* end, int value, unsigned int radix,
                              const unsigned short* digits);
int USTR_writenumber(unsigned short** output, int value, int radix, int flags, int width,
                     int precision, const unsigned short* digits);
void USTR_vsprintf(unsigned short* destination, const unsigned short* format, va_list args);
void USTR_sprintf(unsigned short* destination, const unsigned short* format, ...);
}

#endif
