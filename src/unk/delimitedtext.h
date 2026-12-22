// delimitedtext.h: reads the values of a text file whose values are separated by commas and line ends
// (unk_80328234.cpp). Each call takes one value and moves cursor past it; remaining counts the bytes
// that are left. The file name is ours.
#ifndef DELIMITEDTEXT_H
#define DELIMITEDTEXT_H

extern "C" {
// The text is good until the next read. 0 at the end of the file.
void ReadDelimitedToken(const char** cursor, const char** text, unsigned int* remaining,
                        char separator);
int ReadDelimitedFloat(const char** cursor, unsigned int* remaining, float* value, char separator);
int ReadDelimitedIntInRange(const char** cursor, unsigned int* remaining, int* value, int minimum,
                            int maximum, char separator);
}

#endif
