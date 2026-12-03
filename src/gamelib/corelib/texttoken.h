#ifndef GAMELIB_CORELIB_TEXTTOKEN_H
#define GAMELIB_CORELIB_TEXTTOKEN_H

void CopyToken(const char* str, int len, char* token, int capacity, char sep, int* tokenLen);
unsigned int ShiftToGraphicText(char* str, unsigned int len, unsigned int start);

#endif
