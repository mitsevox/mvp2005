#include "unk/platformruntime.h"

// Passes the hot-reset mode and the explicit boot-menu request to the OS.
extern "C" void HotResetToBootMenu()
{
    const int hotReset = 1;
    OSResetSystem(hotReset, 1, 1);
}
