#ifndef GAMELIB_CORELIB_TEXTTOKEN_H
#define GAMELIB_CORELIB_TEXTTOKEN_H

// Counts the characters before the separator or the end of the text.
void MeasureToken(const char* str, char sep, int* len);
void CopyToken(const char* str, int len, char* token, int capacity, char sep, int* tokenLen);
// Copies the visible characters at the start of the text and tells how many there were.
void CopyGraphicToken(const char* str, int len, char* token, int capacity, int* tokenLen);
// Moves the cursor past the first copy of the token.
void SkipPastToken(const char** cursor, unsigned int len, const char* token, unsigned int tokenLen);
// Counts the characters before the separator or the end of the text.
int GetTokenLength(const char* str, char sep);
// Reads the hexadecimal number at the start of the text. Only the first len characters are looked
// at, or the first 30 when len is 0.
unsigned int ReadHexNumber(const char* str, int len);
unsigned int ShiftToGraphicText(char* str, unsigned int len, unsigned int start);

#endif
