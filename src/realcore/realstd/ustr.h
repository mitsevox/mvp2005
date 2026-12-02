#ifndef REALSTD_USTR_H
#define REALSTD_USTR_H

extern "C" {
void USTR_decodehex(unsigned short* destination, const unsigned char* source);
void USTR_encodehex(char* destination, const unsigned short* source);
int USTR_strlen(const unsigned short* text);
int USTR_findchar(const unsigned short* text, int character);
int USTR_strcmp(const unsigned short* left, const unsigned short* right);
int USTR_strncmp(const unsigned short* left, const unsigned short* right, int limit);
void USTR_strcpy(unsigned short* destination, const unsigned short* source);
void USTR_strncpy(unsigned short* destination, const unsigned short* source, int limit);
void USTR_frombytes(unsigned short* destination, const unsigned char* source);
void USTR_substitute(unsigned short* destination, const unsigned short* format,
                     const unsigned short* first);
void USTR_substitute2(unsigned short* destination, const unsigned short* format,
                      const unsigned short* first, const unsigned short* second);
unsigned short* USTR_writeunsigned(unsigned short* end, unsigned int value, unsigned int radix,
                                   const unsigned short* digits);
unsigned short* USTR_writeabs(unsigned short* end, int value, unsigned int radix,
                              const unsigned short* digits);
}

#endif
