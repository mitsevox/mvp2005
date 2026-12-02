#ifndef REALMEMCARD_LOCALE_H
#define REALMEMCARD_LOCALE_H

namespace Realmc {

// Memory-card message formatting, named in the FIFA 2005 and UEFA maps.
class Locale {
public:
    static void SetLocaleGetStrCallback(char* (*callback)(int));
    static unsigned short* GetString(int id, char* format, ...);
    static int GetWstrLength(const unsigned short* text);

private:
    static char* (*gLocaleCallback)(int);
};

}

#endif
