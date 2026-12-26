/* The buffers that SN ProDG's libc gives to the files a program opens, one pair of address and size per
 * file. This is the library's default, with no buffers: a program that wants some has its own copy. */
#include "newlib_stdio.h"

struct __sbuf _sn_IO_buf[10] = {{0}};
struct __sbuf *_sn_IO_buf_ptr = _sn_IO_buf;
