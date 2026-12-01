// _G_config.h: written here. GCC 2.95's libstdc++ generates this header when it is configured for a
// target; SN ProDG's copy is not public. Only the one macro cmath reads is defined.
#ifndef _G_CONFIG_H
#define _G_CONFIG_H

// The target's math.h defines no C++ abs overloads, so cmath defines abs(double) itself.
#define _G_MATH_H_INLINES 0

#endif
