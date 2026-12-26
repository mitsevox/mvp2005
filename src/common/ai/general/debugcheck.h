#ifndef DEBUGCHECK_H
#define DEBUGCHECK_H

// The checks and the messages of the versions made for testing. This build does nothing with them.
// The names are ours.
static inline void DebugCheck(const bool&)
{
}

#define DebugMessage(format, args...) do { } while (0)

#endif
