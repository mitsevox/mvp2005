#include "common/animation/animactor.h"
#include "common/animation/animclientpool.h"
#include "common/animation/chooser.h"
#include "common/assetmanager/assetmanager.h"
#include "gc/exception/exceptionreport.h"
#include "gc/exception/floatcolor.h"
#include "gc/exception/mapfile.h"
#include "realcore/realfile/syncfile.h"
#include "realcore/realmem.h"
#include "unk/platformruntime.h"
#include <dolphin/os/OSThread.h>
#include <string.h>

extern const char lbl_805C5A64[];
extern const char lbl_805C5A90[];
extern const char lbl_805C5A98[];
extern const char lbl_805C5ABC[];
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

// Initializes the color to opaque black.
cFloatColor::cFloatColor()
{
    mRed = lbl_805C58AC;
    mGreen = lbl_805C58AC;
    mBlue = lbl_805C58AC;
    mAlpha = lbl_805C58B0;
}

// An empty reader has no DVD handle to close.
cGCFileReader::cGCFileReader() : mIsOpen(false) {}

// Starts reading from the beginning of a new file, releasing the previous handle.
void cGCFileReader::Open(const char* path) {
    if (mIsOpen) {
        DVDClose(&mFile);
        mIsOpen = false;
    }
    mNeedsRead = true;
    mNextOffset = 0;
    mAtEnd = false;
    bool open = DVDOpen(path, &mFile) != 0;
    mIsOpen = open;
    mFileLength = open ? mFile.length : 0;
}

// Refills the DVD block on demand and returns its next signed byte.
int cGCFileReader::ReadCharacter() {
    if (!mIsOpen) {
        return 0;
    }
    if (mNeedsRead || mCursor >= (int)sizeof(mBuffer)) {
        mCursor = 0;
        DVDReadAsyncPrio(&mFile, mBuffer, sizeof(mBuffer), mNextOffset, 0, 2);
        while (DVDGetCommandBlockStatus(&mFile.cb)) {
            OSYieldThread();
        }
        mNextOffset += sizeof(mBuffer);
        mNeedsRead = false;
        if (mNextOffset >= mFileLength) {
            mAtEnd = true;
        }
    }
    int cursor = mCursor;
    ++mCursor;
    return mBuffer[cursor];
}

// Reads one line without its terminator and consumes any part that did not fit.
bool cGCFileReader::ReadLine(char* line, int capacity) {
    if (mAtEnd || !mIsOpen) {
        line[0] = 0;
        return false;
    }
    int length = 0;
    int character = ReadCharacter();
    while (character != '\n' && character != 0 && length < capacity) {
        line[length++] = character;
        character = ReadCharacter();
    }
    if (length < capacity) {
        if (length > 0 && character == '\n' && line[length - 1] == '\r') {
            --length;
        }
        line[length] = 0;
    } else {
        line[capacity - 1] = 0;
        while (character != '\n' && character != 0) {
            character = ReadCharacter();
        }
    }
    return !mAtEnd;
}

// Advances the reader to the named line marking the start of a map section.
void cGCFileReader::SkipTo(const char* marker) {
    char line[0x2000] = "";
    do {
        if (ReadLine(line, sizeof(line)) != true || strlen(line) > sizeof(line) - 1) {
            fn_8000C674(0, 26, lbl_805C5A64);
        }
    } while (strcmp(line, marker) != 0);
}

// Positions a new map reader at the initial linker table marker.
cMapFile::cMapFile() {
    Open(lbl_805C5A90);
    SkipTo(lbl_805C5A98);
}

// Restarts the map scan at the beginning of the disc file.
void cMapFile::Reopen() {
    Open(lbl_805C5A90);
}

// Extracts the hexadecimal start and size fields and the following symbol text.
bool cMapFile::GetLine(char* address, char* hexSize, char* name) {
    address[0] = 0;
    hexSize[0] = 0;
    name[0] = 0;
    bool atEnd = !ReadLine(mLine, sizeof(mLine));
    int length = strlen(mLine);
    if (length >= (int)sizeof(mLine)) {
        fn_8000C674(0, 26, lbl_805C5ABC);
    }
    if (length > 0) {
        strncpy(address, mLine, 9);
        address[8] = 0;
    }
    if (length > 9) {
        strncpy(hexSize, mLine + 9, 9);
        hexSize[8] = 0;
    }
    if (length > 23) {
        strncpy(name, mLine + 23, 0x401);
        name[0x400] = 0;
    }
    return !atEnd;
}
