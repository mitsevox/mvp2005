#ifndef GAMELIB_CORELIB_TEXTTOKEN_H
#define GAMELIB_CORELIB_TEXTTOKEN_H

void CopyToken(const char* str, int len, char* token, int capacity, char sep, int* tokenLen);
// Copies the visible characters at the start of the text and tells how many there were.
void CopyGraphicToken(const char* str, int len, char* token, int capacity, int* tokenLen);
// Moves the cursor past the first copy of the token.
void SkipPastToken(const char** cursor, unsigned int len, const char* token, unsigned int tokenLen);
unsigned int ShiftToGraphicText(char* str, unsigned int len, unsigned int start);

#endif
