#include "locale.h"

namespace Realmc {

char* (*Locale::gLocaleCallback)(int) = 0;

// Installs the game string lookup used in memory-card messages.
void Locale::SetLocaleGetStrCallback(char* (*callback)(int)) {
    gLocaleCallback = callback;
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
