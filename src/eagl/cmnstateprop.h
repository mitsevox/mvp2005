#ifndef EAGL_CMNSTATEPROP_H
#define EAGL_CMNSTATEPROP_H

#include "eagl/propertyparser.h"
#include "libc/stdio.h"
#include "libc/string.h"

namespace EAGL {
class GeoPrimState;
}

namespace EAGLInternal {

// An argument as a flag.
inline bool StringToBool(const char* text) { return strcmp(text, "true") == 0; }

// An argument as a hexadecimal number.
inline unsigned int StringToHex(const char* text) {
    unsigned int value;
    sscanf(text, "0x%x", &value);
    return value;
}

int StringToCommonStateEnum(const char* name);
int StringToPlatformStateEnum(const char* name);
void HandleDefaultStateProp(EAGL::GeoPrimState& state, const Property& property);

} // namespace EAGLInternal

#endif
