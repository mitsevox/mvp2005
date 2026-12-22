/* Imported from emoose/re4 @ feb6805b (include/libc/stdlib.h), based on doldecomp/dolsdk2004. Dolphin SDK header. */
#ifndef _STDLIB_H_
#define _STDLIB_H_

#include <stddef.h>
/* wchar_t is a keyword in C++; wchar.h's stdio.h is the SDK's, which ProDG cannot read. */
#if !defined(__cplusplus) || defined(__MWERKS__)
#include <wchar.h>
#endif

#define RAND_MAX 32767

#if !defined(__cplusplus) || defined(__MWERKS__)
void exit(int status);
#endif
size_t wcstombs(char *dest, const wchar_t *src, size_t max);

/* ProDG (GCC) C++ code (EA's game) calls these from SN's newlib libc, whose symbols are C. */
#if defined(__cplusplus) && !defined(__MWERKS__)
extern "C" {
void exit(int status) __attribute__((noreturn));
#endif

void srand(unsigned int seed);
int rand(void);
void abort(void);
int atoi(const char *s);
double atof(const char *s);
void *bsearch(const void *key, const void *base, size_t nmemb, size_t size,
              int (*compar)(const void *, const void *));
void qsort(void *base, size_t nmemb, size_t size, int (*compar)(const void *, const void *));
void *malloc(size_t size);
void free(void *ptr);

#if defined(__cplusplus) && !defined(__MWERKS__)
}
#endif

#ifdef __MWERKS__
#define abs(x) __abs(x)
#elif defined(__cplusplus)
static inline int abs(int x)
{
    return x < 0 ? -x : x;
}
#else
static inline int abs(int x)
{
    int mask = x >> 31;
    return (x + mask) ^ mask;
}
#endif

#endif
