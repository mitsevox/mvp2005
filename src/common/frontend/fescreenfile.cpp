// fescreenfile.cpp: builds screens from their text files. See fescreenfile.h.
#include "common/frontend/fescreenfile.h"

// An optional minus sign and digits; stops at the first other character.
int ReadInt(const char* text)
{
    int value = 0;
    bool negative = false;
    if (*text == '-') {
        negative = true;
        ++text;
    }
    while (*text >= '0' && *text <= '9') {
        value = value * 10 + *text - '0';
        ++text;
    }
    if (negative)
        return -value;
    return value;
}

// A quarter turn number other than 0 to 3 gives no turn.
float cFEScreenFile::ReadAngle(int value, int version)
{
    float angle = 0.0f;
    if (version <= 77) {
        switch (value) {
        case 0:
            angle = 0.0f;
            break;
        case 1:
            angle = 1.5707964f;
            break;
        case 2:
            angle = 3.1415927f;
            break;
        case 3:
            angle = 4.712389f;
            break;
        }
    } else {
        angle = value * 0.017453294f;
    }
    return angle;
}
