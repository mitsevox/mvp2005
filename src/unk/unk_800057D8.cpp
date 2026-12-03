#include <dolphin/os/OSReset.h>

// Passes the hot-reset mode and the explicit boot-menu request to the OS.
extern "C" void HotResetToBootMenu()
{
    OSResetSystem(OS_RESET_HOTRESET, 1, TRUE);
}
