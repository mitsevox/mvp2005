#ifndef UNK_8043FDB8_H
#define UNK_8043FDB8_H

// One entry in the diagnostics sample buffer.
struct DiagnosticSample {
    unsigned int mKey;
    float mValues[8];
    int mTag;
};

// In progress. The bounded name is assigned separately from the preceding record state.
class NativeFixedName {
public:
    void SetName(const char* name);

private:
    char mPad00[0x150]; // Other record state before the name.
    char mName[16];
};

// In progress. Two packed byte ranges cache values that callers copy from database rows.
class NativeByteRow {
public:
    void SetFirstByte(int index, unsigned char value);
    unsigned char GetFirstByte(int index) const;
    void SetSecondByte(int index, unsigned char value);
    unsigned char GetSecondByte(int index) const;

private:
    char mPad00[6]; // Record prefix before the first byte range.
    unsigned char mFirst[6];
    unsigned char mSecond[5];
};

// In progress. The receiver takes ownership of its 16-bit buffer.
class NativeWideBufferOwner {
public:
    void ReleaseBuffer();

private:
    char mPad00[0x32C]; // Other state before the buffer slot.
    unsigned short* mBuffer;
};

// In progress. The record retains a copied word array and its element count.
class NativeWordBufferOwner {
public:
    void ReleaseWords();

private:
    char mPad00[0x998]; // Other state before the array and its count.
    unsigned int* mWords;
    unsigned int mCount;
};

#endif
