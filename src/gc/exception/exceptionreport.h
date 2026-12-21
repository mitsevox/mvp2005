#ifndef GC_EXCEPTION_EXCEPTIONREPORT_H
#define GC_EXCEPTION_EXCEPTIONREPORT_H

#include <dolphin/os/OSContext.h>
#include <dolphin/os/OSError.h>

class cMapFile;

// One caller in the crash report's call stack: the return address as eight hex digits, and the
// line of the link map that covers it once that has been found.
struct DiagnosticRecord {
    char mAddress[9];
    char mText[64];
    char mPad49[3]; // Opaque bytes before the text flag.
    int mHasText;
};

// The crash handler. It takes over the console's error handlers, and on a crash prints the
// registers, the code, the call stack and the memory state on screen and to crash.txt.
struct cExceptionHandler {
    DiagnosticRecord mRecords[8];
    cMapFile* mMapFile;
    char mAssertMessage[40];
    char mResourceName[16];
    char mFirstTextureName[16];
    char mSecondTextureName[16];

    cExceptionHandler();
    static cExceptionHandler* Get();

    void RelAssert(bool condition, const char* message);
    void SetResourceName(const char* name);
    void SetFirstTextureName(const char* name);
    void SetSecondTextureName(const char* name);
    bool IsAligned(const void* address, unsigned int alignment);
    void ReportRegisters(OSContext* context, unsigned int dsisr, unsigned int dar);
    void ReportCode(unsigned int* address);
    void ReportCallStack(unsigned int* address, unsigned int* frame);
    void HandleException(OSError error, OSContext* context, unsigned int dsisr, unsigned int dar);
    void ClearRecords();
    void RememberAddress(const char* address);
    int DecodeHexDigit(char digit);
    char AddHexDigit(char lhs, char rhs, int* carry);
    void AddHexAddresses(const char* lhs, const char* rhs, char* sum);
    bool HasLongIndent(const char* line);
    int FindAddressInRange(const char* first, const char* last);
    void ReportCallStackNames();
    void ReportSystem();
};

#endif
