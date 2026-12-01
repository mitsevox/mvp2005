/* newlib 1.8.2 libc/include/assert.h, the assert EA's game code uses from SN ProDG's libc
 * (__assert: src/libc/assert.c). */
#undef assert

#ifdef NDEBUG
#define assert(e) ((void)0)
#else
#define assert(e) ((e) ? (void)0 : __assert(__FILE__, __LINE__, #e))
#endif

#ifndef _ASSERT_H_
#define _ASSERT_H_

#ifdef __cplusplus
extern "C" {
#endif

void __assert(const char *file, int line, const char *failedexpr);

#ifdef __cplusplus
}
#endif

#endif
