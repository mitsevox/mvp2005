#include "common/assetmanager/assetmanager.h"
#include "gc/exception/exceptionreport.h"
#include "realcore/realfile/syncfile.h"
#include <string.h>

extern const char lbl_805C5E58[];
extern HANDLE_def* lbl_8068B6FC;
extern int lbl_8068B700;
extern int lbl_8068B704;
extern "C" unsigned int fn_8014DDAC(const COORD4* rgba);

// Converts four floating-point RGBA channels to a palette color.
extern "C" unsigned int PackFloatRgb5a3Color(const COORD4* rgba)
{
    unsigned int color = fn_8014DDAC(rgba);
    return PackRgb5a3Color(color >> 24, (color >> 16) & 0xFF, (color >> 8) & 0xFF, color & 0xFF);
}

// Uses RGB555 above the alpha cutoff and A3RGB4 for the remaining colors.
extern "C" unsigned int PackRgb5a3Color(unsigned int red, unsigned int green, unsigned int blue,
                                      unsigned int alpha)
{
    unsigned int packed;
    if (alpha > 223) {
        packed = 0x8000 | ((blue >> 3) | (((red & 0xF8) << 7) | ((green & 0xF8) << 2)));
    } else {
        packed = ((blue >> 4) | ((green & 0xF0) | ((red & 0xF0) << 4))) | ((alpha & 0xE0) << 7);
    }
    return packed;
}

// Clears the recorded resource name or copies a supplied name into the fixed field.
void cExceptionHandler::SetResourceName(const char* name)
{
    mResourceName[0] = 0;
    if (name != 0) {
        strncpy(mResourceName, name, sizeof(mResourceName));
    }
}

// Updates the diagnostic name for the first texture binding.
void cExceptionHandler::SetFirstTextureName(const char* name)
{
    mFirstTextureName[0] = 0;
    if (name != 0) {
        strncpy(mFirstTextureName, name, sizeof(mFirstTextureName));
    }
}

// Updates the diagnostic name for the second texture binding.
void cExceptionHandler::SetSecondTextureName(const char* name)
{
    mSecondTextureName[0] = 0;
    if (name != 0) {
        strncpy(mSecondTextureName, name, sizeof(mSecondTextureName));
    }
}

// Tests an address against the low-bit mask for a power-of-two alignment.
bool cExceptionHandler::IsAligned(const void* address, unsigned int alignment)
{
    return (reinterpret_cast<unsigned long>(address) & (alignment - 1)) == 0;
}

// Starts a synchronous diagnostic log at the beginning of the named file.
void OpenDiagnosticLog(const char* filename)
{
    lbl_8068B700 = 1;
    lbl_8068B704 = 0;
    if (!FILESYS_opensync(filename, 6, 100, &lbl_8068B6FC)) {
        lbl_8068B700 = 0;
    }
}

// Appends text to the log or disables writes when called with a null string.
void WriteDiagnosticLog(const char* text)
{
    if (lbl_8068B700 != 0) {
        if (text == 0) {
            lbl_8068B700 = 0;
        } else {
            HANDLE_def* file = lbl_8068B6FC;
            int offset = lbl_8068B704;
            int length = strlen(text);
            lbl_8068B704 += FILESYS_writesync(file, offset, const_cast<char*>(text), length, 100);
        }
    }
}

// Closes the active log and clears its write gate on a failed close.
void CloseDiagnosticLog()
{
    if (lbl_8068B700 != 0) {
        if (!FILESYS_closesync(lbl_8068B6FC, 100)) {
            lbl_8068B700 = 0;
        }
    }
}

// Marks the address and text fields empty in each diagnostic record.
void cExceptionHandler::ClearRecords()
{
    for (int index = 0; index < 8; ++index) {
        mRecords[index].mText[0] = 0;
        mRecords[index].mAddress[0] = 0;
        mRecords[index].mHasText = 0;
    }
}

// Saves a return address in the first empty record, skipping the sentinel.
void cExceptionHandler::RememberAddress(const char* address)
{
    if (strcmp(address, lbl_805C5E58) == 0) {
        return;
    }
    for (int index = 0; index < 8; ++index) {
        if (mRecords[index].mAddress[0] == 0) {
            strncpy(mRecords[index].mAddress, address, sizeof(mRecords[index].mAddress));
            mRecords[index].mAddress[8] = 0;
            break;
        }
    }
}

// Converts a digit from a lowercase hexadecimal address.
int cExceptionHandler::DecodeHexDigit(char digit)
{
    int value = digit - '0';
    int result = digit - 'a' + 10;
    if ((unsigned char)value <= 9) {
        result = value;
    }
    return result;
}

// Adds a pair of hexadecimal digits and updates the carry for the next column.
char cExceptionHandler::AddHexDigit(char lhs, char rhs, int* carry)
{
    int sum = DecodeHexDigit(lhs) + DecodeHexDigit(rhs) + *carry;
    *carry = sum / 16;
    sum -= *carry * 16;
    char encoded;
    if (sum <= 9) {
        encoded = sum + '0';
    } else {
        encoded = sum + 'a' - 10;
    }
    return encoded;
}

// Adds two eight-digit addresses and terminates the eight-digit result.
void cExceptionHandler::AddHexAddresses(const char* lhs, const char* rhs, char* sum)
{
    int carry = 0;
    for (int index = 7; index >= 0; --index) {
        sum[index] = AddHexDigit(lhs[index], rhs[index], &carry);
    }
    sum[8] = 0;
}

// Checks for more than 24 leading spaces within the first 256 bytes of a diagnostic line.
bool cExceptionHandler::HasLongIndent(const char* line)
{
    int count = 0;
    for (int index = 0; index < 256; ++index) {
        if (line[index] != ' ') {
            break;
        }
        ++count;
    }
    return count > 24;
}

// Returns the first unresolved address strictly between the endpoints.
int cExceptionHandler::FindAddressInRange(const char* first, const char* last)
{
    bool found = false;
    for (int index = 0; index < 8; ++index) {
        if (mRecords[index].mHasText == 0 && mRecords[index].mAddress[0] != 0) {
            int lower = strcmp(first, mRecords[index].mAddress);
            found = true;
            if (lower < 0 && strcmp(last, mRecords[index].mAddress) > 0) {
                return index;
            }
        }
    }
    return found ? -1 : -2;
}
