#ifndef EAGL_CMNSTATEPROP_H
#define EAGL_CMNSTATEPROP_H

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
};

int StringToCommonStateEnum(const char* name);
void HandleDefaultStateProp(EAGL::GeoPrimState& state, const Property& property);

} // namespace EAGLInternal

#endif
