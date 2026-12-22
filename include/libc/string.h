/* Imported from emoose/re4 @ feb6805b (include/libc/string.h), based on doldecomp/dolsdk2004. Dolphin SDK header. */
#ifndef _STRING_H_
#define _STRING_H_

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

void *memcpy(void *dest, const void *src, size_t num);
void *memmove(void *dest, const void *src, size_t num);
void *memset(void *dest, int ch, size_t count);
int memcmp(const void *ptr1, const void *ptr2, size_t num);

size_t strlen(const char *s);
char *strcpy(char *dest, const char *src);
#if defined(__GNUC__)
char *strcat(char *dest, const char *src);
#endif
char *strncpy(char *dest, const char *src, size_t num);
int strcmp(const char *s1, const char *s2);
int strncmp(const char *s1, const char *s2, size_t n);
int strcasecmp(const char *s1, const char *s2);
char *strncat(char *dest, const char *src, size_t n);
char *strchr(const char *str, int c);
#if defined(__GNUC__)
char *strrchr(const char *str, int c);
char *strstr(const char *str, const char *substr);
char *strtok(char *str, const char *delimiters);
#endif

#ifdef __cplusplus
}
#endif

#endif
