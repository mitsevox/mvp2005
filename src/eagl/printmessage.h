#ifndef EAGL_PRINTMESSAGE_H
#define EAGL_PRINTMESSAGE_H

namespace EAGL {

// The highest verbosity that is printed.
extern int gPrintVerboseness;

// Prints a diagnostic when its verbosity is enabled.
int PrintMessage(int verbosity, const char* format, ...);
void SetPrintMessageVerbosity(int verbosity);

} // namespace EAGL

// Tells the game's programmers that a call is going away and what to use instead.
#define EAGL_DEPRECATED(oldName, version, newName)                                                \
    PrintMessage(0, "\n----------------------\n");                                                \
    PrintMessage(0, "%s has been deprecated\n", oldName);                                         \
    PrintMessage(0, "and will be removed in EAGL %s.  It has been replaced\n", version);          \
    PrintMessage(0, "by %s, so please change\n", newName);                                        \
    PrintMessage(0, "your code over now so you won't get broken when the old function is "        \
                    "removed.\n");                                                                \
    PrintMessage(0, "----------------------\n\n")

#endif
