/* Imported from emoose/re4 @ feb6805b (include/libc/ctype.h), based on doldecomp/dolsdk2004. Dolphin SDK header. */
#ifndef _DOLPHIN_LIBC_CTYPE_H_
#define _DOLPHIN_LIBC_CTYPE_H_

int tolower(int c);

#if defined(__GNUC__)
// SN newlib classifies characters with a table whose first entry is reserved.
#ifdef __cplusplus
extern "C" {
#endif
extern const char _ctype_[];
#ifdef __cplusplus
}
#endif

#define isupper(c) ((_ctype_ + 1)[(unsigned)(c)] & 01)
#define islower(c) ((_ctype_ + 1)[(unsigned)(c)] & 02)
#define isdigit(c) ((_ctype_ + 1)[(unsigned)(c)] & 04)
#define toupper(c) \
    __extension__({ int __x = (c); islower(__x) ? (__x - 'a' + 'A') : __x; })
#define tolower(c) \
    __extension__({ int __x = (c); isupper(__x) ? (__x - 'A' + 'a') : __x; })
#endif

#endif // _DOLPHIN_LIBC_CTYPE_H_
