#ifndef EAGL_PRINTMESSAGE_H
#define EAGL_PRINTMESSAGE_H

namespace EAGL {

// Prints a diagnostic when its verbosity is enabled.
int PrintMessage(int verbosity, const char* format, ...);

} // namespace EAGL

#endif
