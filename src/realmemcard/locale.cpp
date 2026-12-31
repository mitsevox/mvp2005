#include "locale.h"

#include <stdarg.h>
#include <stdlib.h>
#include <string.h>

namespace Realmc {

enum {
    kTextBuffers = 5, // A dialog with four buttons needs all of them.
    kTextLength = 1024
};

static unsigned short sTextBuffers[kTextBuffers][kTextLength] __attribute__((aligned(16)));
static int sNextTextBuffer = 0;
char* (*Locale::gLocaleCallback)(int) = 0;

// Installs the game string lookup used in memory-card messages.
void Locale::SetLocaleGetStrCallback(char* (*callback)(int)) {
    gLocaleCallback = callback;
}

// The game's text for a message with its values filled in: %1 stands for the first value, %2 for the
// second and so on, and the format names the type of each one. Quote marks in the game's text are left
// out. The result is in one of five buffers used in turn, so a dialog can hold the texts of its message
// and its buttons at the same time.
unsigned short* Locale::GetString(int id, char* format, ...) {
    va_list args;
    int length = format ? strlen(format) : 0;

    va_start(args, format);
    int values[8];
    char* type = format;
    for (int i = 0; i < length; ++i, ++type) {
        switch (*type) {
        case 'c': // No message has one. A character arrives as a whole word, so this would read its top byte.
            values[i] = va_arg(args, char);
            break;
        case 'd':
            values[i] = va_arg(args, int);
            break;
        case 'p':
            values[i] = (int)va_arg(args, void*);
            break;
        case 's':
            values[i] = (int)va_arg(args, unsigned short*);
            break;
        }
    }
    va_end(args);

    char* message = gLocaleCallback(id);
    if (!message) {
        return 0;
    }

    int index = sNextTextBuffer;
    unsigned short* out = sTextBuffers[index];
    const short* text = (const short*)message;
    bool isValue = false;
    do {
        if (isValue) {
            // The low byte of the wide digit and the zero after it read as a one-digit string.
            int number = atoi((const char*)text + 1) - 1;
            switch (format[number]) {
            case 's':
                for (unsigned short* string = (unsigned short*)values[number]; *string; ++string) {
                    *out++ = *string;
                }
                break;
            case 'd': {
                char digits[24];
                int value = values[number];
                if (value < 0) {
                    *out++ = '-';
                    value = -value;
                }
                int rest = value;
                int count = 0;
                do {
                    rest /= 10;
                    ++count;
                } while (rest);
                digits[count] = 0;
                do {
                    digits[--count] = value % 10 + '0';
                    value /= 10;
                } while (count);
                for (char* digit = digits; *digit; ++digit) {
                    *out++ = *digit;
                }
                break;
            }
            }
            isValue = false;
        } else if (*text == '%') {
            isValue = true;
        } else if (*text != '"') {
            *out++ = *text;
        }
    } while (*text++);
    *out = 0;

    sNextTextBuffer = (sNextTextBuffer + 1) % kTextBuffers;
    return sTextBuffers[index];
}

// Counts wide characters before the terminator. A null string has length zero.
int Locale::GetWstrLength(const unsigned short* text) {
    int length = 0;
    if (text) {
        while (*text++) {
            ++length;
        }
    }
    return length;
}

}
