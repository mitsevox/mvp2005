/* newlib's libc/reent/impure.c: the C library's state, for a program with one thread. */
#include "newlib_stdio.h"

struct _reent impure_data = _REENT_INIT(impure_data);
struct _reent *_impure_ptr = &impure_data;
