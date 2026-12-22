/* Imported from emoose/re4 @ feb6805b (include/libc/stdio.h), based on doldecomp/dolsdk2004. Dolphin SDK header. */
#ifndef _STDIO_H_
#define _STDIO_H_

#include <stdarg.h>

typedef struct
{
    int unk0;
    unsigned short unk4b0:7;
    unsigned short unk4b7:3;
    unsigned short unk4b10:2;
    unsigned short unk4b12:1;
    unsigned char filler6[0x14-0x6];
    int unk14;
    int unk18;
    int unk1C;
    int unk20;
    int unk24;
    int unk28;
    unsigned char filler2C[0x30-0x2C];
    int unk30;
    unsigned char filler34[0x3C-0x34];
    int (*unk3C)();
    unsigned char filler40[4];
    int unk44;
} FILE;

#ifdef __cplusplus
extern "C" {
#endif

#ifndef __MWERKS__
/* newlib 1.8.2's sys/reent.h, up to the streams stdio.h's macros read. SN's libc keeps the pointer
   in small data; the attribute says so to code built without small data. */
struct _reent {
    int _errno;
    FILE *_stdin, *_stdout, *_stderr;
};
extern struct _reent *_impure_ptr __attribute__((sda));

#define stdin (_impure_ptr->_stdin)
#define stdout (_impure_ptr->_stdout)
#define stderr (_impure_ptr->_stderr)

int vfprintf(FILE *stream, const char *format, va_list arg);
FILE *fopen(const char *file, const char *mode);
int fclose(FILE *stream);
int fprintf(FILE *stream, const char *format, ...);
#endif

int puts(const char *s);
int printf(const char *, ...);
int sprintf(char *s, const char *format, ...);
int sscanf(const char *s, const char *format, ...);
int vprintf(const char *format, va_list arg);
int vsprintf(char *s, const char *format, va_list arg);

#ifdef __cplusplus
}
#endif

#endif
