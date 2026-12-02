// The FIFA and UEFA map entries and retail version parser place this unit.
#include "interfaceimp.h"

extern char* (*lbl_806EEA68)(int);

namespace Realmc {

// Reads one decimal component of a localized version string.
int GetVersionNumber(const short*& version) {
    int number = 0;
    while (*version == ' ' || *version == '.') {
        ++version;
    }
    for (; *version >= '0' && *version <= '9'; ++version) {
        number *= 10;
        number += *version - '0';
    }
    return number;
}

// Reads the three components of each installed version string.
void InterfaceImp::CheckVersion() {
    const short* version = reinterpret_cast<const short*>(lbl_806EEA68(1));
    const short* otherVersion = reinterpret_cast<const short*>(lbl_806EEA68(2));

    GetVersionNumber(version);
    GetVersionNumber(version);
    GetVersionNumber(version);
    GetVersionNumber(otherVersion);
    GetVersionNumber(otherVersion);
    GetVersionNumber(otherVersion);
}

// Keeps the shared interface alive for another caller.
int InterfaceImp::AddRef() {
    return ++mRefCount;
}

}
