// The encoder precedes the identified RefPack decoder objects. Its original file is unresolved.
extern "C" int fn_80401044(const unsigned char* input, int length, char* packed,
                           int windowSize, int mode);

extern int lbl_806EEB08;
extern int lbl_806EEB10;

// Bounds a potential back-reference by the available input length.
extern "C" unsigned int RefPackMatchLength(const unsigned char* left, const unsigned char* right,
                                          unsigned int maxLength) {
    unsigned int length = 0;
    while (length < maxLength && *left++ == *right++) {
        ++length;
    }
    return length;
}

// Adds the short or extended size header. A null destination counts bytes without writing.
extern "C" int RefPackEncode(const unsigned char* input, int length, char* packed) {
    int windowSize = lbl_806EEB08;
    int mode = lbl_806EEB10;
    int headerSize;
    unsigned int lengthBits = length;
    if (length > 0xFFFFFF) {
        if (packed) {
            packed[0] = 0x90;
            packed[1] = 0xFB;
            char* sizeField = packed + 2;
            sizeField[0] = lengthBits >> 24;
            sizeField[1] = lengthBits >> 16;
            sizeField[2] = lengthBits >> 8;
            sizeField[3] = lengthBits;
        }
        headerSize = 6;
    } else {
        if (packed) {
            packed[0] = 0x10;
            packed[1] = 0xFB;
            char* sizeField = packed + 2;
            sizeField[0] = lengthBits >> 16;
            sizeField[1] = lengthBits >> 8;
            sizeField[2] = lengthBits;
        }
        headerSize = 5;
    }
    return headerSize + fn_80401044(input, length, packed ? packed + headerSize : 0,
                                    windowSize, mode);
}

// Lets the caller measure the encoded data before providing a destination.
extern "C" int RefPackEncodeOrMeasure(const unsigned char* input, int length, char* packed,
                                      int writeOutput) {
    return RefPackEncode(input, length, writeOutput ? packed : 0);
}
