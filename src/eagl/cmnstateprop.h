#ifndef EAGL_CMNSTATEPROP_H
#define EAGL_CMNSTATEPROP_H

#include "libc/stdio.h"
#include "libc/string.h"

namespace EAGL {
class GeoPrimState;
}

namespace EAGLInternal {

// One named rendering property and its text arguments.
struct Property {
    const char* mName;
    int mNumArguments;
    const char** mArguments;

    // Property names can be reused with different argument counts.
    bool Matches(const char* name, int numArguments) const {
        if (mNumArguments == numArguments) {
            return strcmp(name, mName) == 0;
        }
        return false;
    }

    // The argument at index as a flag.
    bool GetBool(int index) const { return strcmp(mArguments[index], "true") == 0; }

    // The argument at index as a hexadecimal number.
    unsigned int GetHex(int index) const {
        unsigned int value;
        sscanf(mArguments[index], "0x%x", &value);
        return value;
    }
};

int StringToCommonStateEnum(const char* name);
void HandleDefaultStateProp(EAGL::GeoPrimState& state, const Property& property);

} // namespace EAGLInternal

#endif
