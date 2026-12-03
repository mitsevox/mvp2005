#ifndef GC_EXCEPTION_EXCEPTIONREPORT_H
#define GC_EXCEPTION_EXCEPTIONREPORT_H

// In progress. Known fields from the eight-entry diagnostic record array.
struct DiagnosticRecord {
    char mAddress[9];
    char mText[64];
    char mPad49[3]; // Opaque bytes before the text flag.
    int mHasText;
};

// In progress. Known fields from the diagnostic context allocated by 0x8014EB44.
struct cExceptionHandler {
    DiagnosticRecord mRecords[8];
    char mPad280[44]; // Opaque state between the records and the resource names.
    char mResourceName[16];
    char mFirstTextureName[16];
    char mSecondTextureName[16];

    void SetResourceName(const char* name);
    void SetFirstTextureName(const char* name);
    void SetSecondTextureName(const char* name);
    bool IsAligned(const void* address, unsigned int alignment);
    void ClearRecords();
    void RememberAddress(const char* address);
    int DecodeHexDigit(char digit);
    char AddHexDigit(char lhs, char rhs, int* carry);
    void AddHexAddresses(const char* lhs, const char* rhs, char* sum);
    bool HasLongIndent(const char* line);
    int FindAddressInRange(const char* first, const char* last);
};

extern "C" cExceptionHandler* fn_8014EB44();
extern "C" void fn_8014EB90(cExceptionHandler* report, bool ok, const char* message);

#endif
