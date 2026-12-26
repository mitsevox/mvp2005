/* Imported from emoose/re4 @ feb6805b (src/lib/__ppc_eabi_init.c), based on doldecomp/dolsdk2004. Nintendo Dolphin SDK 2004 Patch 1, os library; names are Nintendo's. */
/* Metrowerks PowerPC EABI runtime (__ppc_eabi_init.c) as linked into the ProDG build: the static
 * constructor walk runs over the game's own _ctors_data table (see tors.c) and abort() halts the CPU. */
#include <dolphin/base/PPCArch.h>
#include <dolphin/os.h>

typedef void (*voidfunctionptr)(void);

extern voidfunctionptr _ctors_data[];

static void __init_cpp(void);
void _ExitProcess(void);

/* Turns the float unit on and sets up the paired registers, the float registers and the caches. SN's
 * start-up code (libsn/crt0.s) calls it before it clears .bss. */
/* clang-format off */
__declspec(section ".init") asm void __init_hardware(void)
{
    nofralloc

    mfmsr r0
    ori r0, r0, 0x2000
    mtmsr r0
    mflr r31
    bl __OSPSInit
    bl __OSFPRInit
    bl __OSCacheInit
    mtlr r31
    blr
}
/* clang-format on */

__declspec(weak) extern void __init_user(void)
{
    __init_cpp();
}

static void __init_cpp(void)
{
    voidfunctionptr *constructor;

    for (constructor = _ctors_data; *constructor; constructor++) {
        (*constructor)();
    }
}

__declspec(weak) extern void abort(void)
{
    _ExitProcess();
}

__declspec(weak) extern void _ExitProcess(void)
{
    PPCHalt();
}
