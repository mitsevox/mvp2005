/* The buffers that SN ProDG's libc gives to the files a program opens, one pair of address and size per
 * file. All ten pairs are empty here. */
#include "newlib_stdio.h"

struct __sbuf _sn_IO_buf[10] = {{0}};
struct __sbuf *_sn_IO_buf_ptr = _sn_IO_buf;
