#ifndef COMMON_DEVELOPMENTSWITCHES_H
#define COMMON_DEVELOPMENTSWITCHES_H

// Looks up a switch of the developers' mvp.ini file. The shipping game ignores the file, so every
// switch is off.
inline bool IsDevelopmentSwitchOn(const char*) { return false; }

#endif
