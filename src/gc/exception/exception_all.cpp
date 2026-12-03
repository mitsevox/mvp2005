#include "common/animation/animactor.h"
#include "common/animation/chooser.h"
#include "common/assetmanager/assetmanager.h"
#include "gc/exception/exceptionreport.h"
#include "realcore/realfile/syncfile.h"
#include "realcore/realmem.h"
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


// In progress. This prefix holds the owner's three animation clients.
class cAnimClientPool {
public:
    void Add(cAnimClient* client);
    void Clear();
    int Count() const;

private:
    char mPad00[8]; // The two words before the client slots are outside this prefix's operations.
    cAnimClient* mClients[3];
};

// Stores an incoming client in the first available slot.
void cAnimClientPool::Add(cAnimClient* client)
{
    if (client) {
        for (int index = 0; index < 3; ++index) {
            if (!mClients[index]) {
                mClients[index] = client;
                return;
            }
        }
    }
}

// Destroys owned clients and makes their slots available again.
void cAnimClientPool::Clear()
{
    for (int index = 0; index < 3; ++index) {
        if (mClients[index]) {
            delete mClients[index];
            mClients[index] = 0;
        }
    }
}

// Counts the slots holding an owned client.
int cAnimClientPool::Count() const
{
    int count = 0;
    for (int index = 0; index < 3; ++index) {
        if (mClients[index]) {
            ++count;
        }
    }
    return count;
}

extern "C" unsigned int fn_8014849C();
extern unsigned int lbl_8068B5DC[3];
extern unsigned int lbl_8068B5E8[3];
extern float lbl_8068B5F4;

// Records the first tick of a measured interval.
extern "C" void MarkIntervalStart(int index)
{
    lbl_8068B5DC[index] = fn_8014849C();
}

// Records the last tick of a measured interval.
extern "C" void MarkIntervalEnd(int index)
{
    lbl_8068B5E8[index] = fn_8014849C();
}

// Reports the unsigned tick difference in the configured timing units.
extern "C" float ReadElapsedInterval(int index)
{
    unsigned int elapsed = lbl_8068B5E8[index] - lbl_8068B5DC[index];
    float cycles = elapsed;
    return cycles / lbl_8068B5F4;
}

extern const unsigned int lbl_805C5F90[6];

// Restores the default internal state and clears the previous draw.
void cRandomGenerator::Reset()
{
    MEM_copy(mSeedWords, lbl_805C5F90, sizeof(mSeedWords));
    mLastResult = 0;
}

// Offsets each of the six state words from the supplied seed.
void cRandomGenerator::SetSeed(unsigned int seed)
{
    seed += 0xF22D0E56U;
    mSeedWords[0] = seed;
    seed += 0x96041893U;
    mSeedWords[1] = seed;
    seed += 0x3DF3B646U;
    mSeedWords[2] = seed;
    seed += 0x40DDE76DU;
    mSeedWords[3] = seed;
    seed += 0x97327AE1U;
    mSeedWords[4] = seed;
    seed += 0xD1A9FBE7U;
    mSeedWords[5] = seed;
}


extern const float lbl_805C58AC;
extern const float lbl_805C58B0;

// Stores red, green, blue and alpha as four float channels.
class cFloatColor {
public:
    cFloatColor();

private:
    float mRed;
    float mGreen;
    float mBlue;
    float mAlpha;
};

// Initializes the color to opaque black.
cFloatColor::cFloatColor()
{
    mRed = lbl_805C58AC;
    mGreen = lbl_805C58AC;
    mBlue = lbl_805C58AC;
    mAlpha = lbl_805C58B0;
}
