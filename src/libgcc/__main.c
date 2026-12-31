/* Imported from emoose/re4 @ feb6805b (src/lib/__main.c). GCC 2.95.3 libgcc2.c L__main as built into SN ProDG's crt. */
/* SN ProDG crt: gcc 2.95.3 libgcc2.c L__main; built as part of the crt with -G 0, so `initialized' is plain
 * .bss addressed with lis/lwz. re4's file leaves __do_global_dtors and _exit_dummy_ref out; here they are as in
 * libgcc2.c, because the game kept their data. */
#include "tconfig.h"
#include "gbl-ctors.h"

/* Run all the global destructors on exit from the program.  */

void __do_global_dtors()
{
    static func_ptr *p = __DTOR_LIST__ + 1;
    while (*p) {
        p++;
        (*(p - 1))();
    }
}

/* Run all the global constructors on entry to the program.  */

/* Make sure the exit routine is pulled in to define the globals as
   bss symbols, just in case the linker does not automatically pull
   bss definitions from the library.  */

extern int _exit_dummy_decl;
int *_exit_dummy_ref = &_exit_dummy_decl;

void __do_global_ctors()
{
    DO_GLOBAL_CTORS_BODY;
}

/* Subroutine called automatically by `main'.
   Compiling a global function named `main'
   produces an automatic call to this function at the beginning.  */

void __main()
{
    /* Support recursive calls to `main': run initializers just once.  */
    static int initialized;
    if (!initialized) {
        initialized = 1;
        __do_global_ctors();
    }
}
