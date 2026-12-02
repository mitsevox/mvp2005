#include "ustr.h"

// Counts code units before the terminator.
extern "C" int USTR_strlen(const unsigned short* text) {
    int length = 0;
    while (*text) {
        ++text;
        ++length;
    }
    return length;
}

// Returns the first matching character's index, or 0xffff if it is absent.
extern "C" int USTR_findchar(const unsigned short* text, int character) {
    int index = 0;
    if (*text) {
        do {
            if (*text == character) {
                return index;
            }
            ++text;
            ++index;
        } while (*text);
    }
    return 0xffff;
}

// Compares two complete zero-terminated strings.
extern "C" int USTR_strcmp(const unsigned short* left, const unsigned short* right) {
    return USTR_strncmp(left, right, 0x7fffffff);
}

// Returns the difference at the first unequal pair within the limit.
extern "C" int USTR_strncmp(const unsigned short* left, const unsigned short* right, int limit) {
    int difference = 0;
    for (int i = 0; i < limit && difference == 0; ++i) {
        difference = left[i] - right[i];
        if (!left[i]) {
            break;
        }
    }
    return difference;
}

// Copies a complete zero-terminated string.
extern "C" void USTR_strcpy(unsigned short* destination, const unsigned short* source) {
    USTR_strncpy(destination, source, 0x7fffffff);
}

// Copies up to limit code units and adds a terminator.
extern "C" void USTR_strncpy(unsigned short* destination, const unsigned short* source, int limit) {
    int i = 0;
    for (; i < limit && source[i]; ++i) {
        destination[i] = source[i];
    }
    destination[i] = 0;
}

// Widens every unsigned byte, including the string terminator.
extern "C" void USTR_frombytes(unsigned short* destination, const unsigned char* source) {
    int i = 0;
    for (; source[i]; ++i) {
        destination[i] = source[i];
    }
    destination[i] = 0;
}

// Supplies the string used for %1.
extern "C" void USTR_substitute(unsigned short* destination, const unsigned short* format,
                                const unsigned short* first) {
    USTR_substitute2(destination, format, first, 0);
}

// Replaces %1 and %2 with their supplied strings.
extern "C" void USTR_substitute2(unsigned short* destination, const unsigned short* format,
                                 const unsigned short* first, const unsigned short* second) {
    while (*format) {
        if (*format == '%' && format[1] == '1') {
            USTR_strcpy(destination, first);
            format += 2;
            destination += USTR_strlen(first);
        } else if (*format == '%' && format[1] == '2') {
            USTR_strcpy(destination, second);
            format += 2;
            destination += USTR_strlen(second);
        } else {
            *destination++ = *format++;
        }
    }
    *destination = 0;
}

// Writes the radix digits backward and returns the first digit.
extern "C" unsigned short* USTR_writeunsigned(unsigned short* end, unsigned int value,
                                              unsigned int radix, const unsigned short* digits) {
    if (!value) {
        *--end = digits[0];
    } else {
        do {
            *--end = digits[value % radix];
            value /= radix;
        } while (value);
    }
    return end;
}

// Writes a signed value's magnitude using the same radix digits.
extern "C" unsigned short* USTR_writeabs(unsigned short* end, int value, unsigned int radix,
                                         const unsigned short* digits) {
    unsigned int magnitude = value;
    if (value < 0) {
        magnitude = -magnitude;
    }
    return USTR_writeunsigned(end, magnitude, radix, digits);
}
