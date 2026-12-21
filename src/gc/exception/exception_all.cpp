// exception_all.cpp: the platform folder as EA built it, one translation unit that includes each of
// its source files in turn: the start-up and game loop, colours, base positions, the link map
// reader and the crash handler. The name is ours. Of EA's files only ddtrap.cpp is known.
#include "common/ai/player/player.h"
#include "common/animation/animactor.h"
#include "common/animation/animclientpool.h"
#include "common/animation/chooser.h"
#include "common/assetmanager/assetmanager.h"
#include "gc/exception/basepositions.h"
#include "gc/exception/floatcolor.h"
#include "gc/exception/mapfile.h"
#include "realcore/realmath.h"
#include "realcore/realmem.h"
#include "unk/platformruntime.h"
#include <dolphin/os/OSThread.h>
#include <string.h>

#define CLAMP(value, low, high) ((value) > (high) ? (high) : ((value) < (low) ? (low) : (value)))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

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

// A number from 0 to range - 1, or 0 for an empty range. The six state words are added up with
// carries and the last one counts the calls. The caller's file and line are not used here.
unsigned int cRandomGenerator::Random(unsigned int range, const char* file, int line)
{
    unsigned int carry = 0;
    unsigned int sum = mSeedWords[5] + mSeedWords[4];
    if (sum < mSeedWords[5] || sum < mSeedWords[4])
        carry = 1;
    mSeedWords[4] = sum;
    sum = sum + mSeedWords[3] + carry;
    carry = sum < mSeedWords[3];
    mSeedWords[3] = sum;
    sum = sum + mSeedWords[2] + carry;
    carry = sum < mSeedWords[2];
    mSeedWords[2] = sum;
    sum = sum + mSeedWords[1] + carry;
    carry = sum < mSeedWords[1];
    mSeedWords[1] = sum;
    sum = sum + mSeedWords[0] + carry;
    mSeedWords[0] = sum;
    if (++mSeedWords[5] == 0) {
        if (++mSeedWords[4] == 0) {
            if (++mSeedWords[3] == 0) {
                if (++mSeedWords[2] == 0) {
                    if (++mSeedWords[1] == 0)
                        sum = ++mSeedWords[0];
                }
            }
        }
    }
    if (range)
        mLastResult = sum % range;
    else
        mLastResult = 0;
    return mLastResult;
}

inline COORD4 operator*(const COORD4& v, float s)
{
    COORD4 r;
    r.x = v.x * s;
    r.y = v.y * s;
    r.z = v.z * s;
    r.w = v.w * s;
    return r;
}

inline COORD4 operator/(const COORD4& v, float s)
{
    COORD4 r;
    float inverse = 1.0f / s;
    r.x = v.x * inverse;
    r.y = v.y * inverse;
    r.z = v.z * inverse;
    r.w = v.w * inverse;
    return r;
}

// Limits a colour channel to what fits in a byte.
inline float ClampChannel(const float& value)
{
    return CLAMP(value, 0.0f, 255.0f);
}

// Four colour bytes in one word, from the top byte down. Which channel goes where is up to the
// packing function.
union PackedColor {
    unsigned int word;
    struct {
        unsigned int first : 8;
        unsigned int second : 8;
        unsigned int third : 8;
        unsigned int fourth : 8;
    } bytes;
};

// Initializes the color to opaque black.
cFloatColor::cFloatColor()
{
    mColor.x = 0.0f;
    mColor.y = 0.0f;
    mColor.z = 0.0f;
    mColor.w = 1.0f;
}

// A colour from channels that run from 0 to maximum, clamped to that range.
cFloatColor::cFloatColor(float red, float green, float blue, float alpha, float maximum)
{
    float scale = 1.0f / maximum;
    mColor.x = scale * CLAMP(red, 0.0f, maximum);
    mColor.y = scale * CLAMP(green, 0.0f, maximum);
    mColor.z = scale * CLAMP(blue, 0.0f, maximum);
    mColor.w = scale * CLAMP(alpha, 0.0f, maximum);
}

// The same from a four-part vector, without the clamp.
cFloatColor::cFloatColor(const COORD4& color, float maximum)
{
    mColor = color / maximum;
}

// A colour from byte channels, 0 to 255.
cFloatColor::cFloatColor(int red, int green, int blue, int alpha)
{
    const float scale = 1.0f / 255.0f;
    mColor.x = red > 255 ? 1.0f : MAX(0.0f, (float)red) * scale;
    mColor.y = green > 255 ? 1.0f : MAX(0.0f, (float)green) * scale;
    mColor.z = blue > 255 ? 1.0f : MAX(0.0f, (float)blue) * scale;
    mColor.w = alpha > 255 ? 1.0f : MAX(0.0f, (float)alpha) * scale;
}

// Converts the colour to a palette entry.
unsigned int cFloatColor::PackRgb5a3() const
{
    unsigned int color = PackRgba();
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

// The colour as red, green, blue and alpha bytes, rounded to the nearest value.
unsigned int cFloatColor::PackRgba() const
{
    COORD4 scaled = mColor * 255.0f;
    PackedColor packed;
    unsigned char red = (unsigned char)(ClampChannel(scaled.x) + 0.5f);
    packed.bytes.first = red;
    unsigned char green = (unsigned char)(ClampChannel(scaled.y) + 0.5f);
    packed.bytes.second = green;
    unsigned char blue = (unsigned char)(ClampChannel(scaled.z) + 0.5f);
    packed.bytes.third = blue;
    unsigned char alpha = (unsigned char)(ClampChannel(scaled.w) + 0.5f);
    packed.bytes.fourth = alpha;
    return packed.word;
}

// Blends two colours: from at fraction 0, to at fraction 1.
void cFloatColor::Lerp(float fraction, const cFloatColor& from, const cFloatColor& to)
{
    COORD4 a = from.GetColor();
    COORD4 b = to.GetColor();
    float remaining = 1.0f - fraction;
    mColor.x = remaining * a.x + fraction * b.x;
    mColor.y = remaining * a.y + fraction * b.y;
    mColor.z = remaining * a.z + fraction * b.z;
    mColor.w = remaining * a.w + fraction * b.w;
}

// The colour as blue, green, red and alpha bytes, rounded down.
unsigned int cFloatColor::PackBgra() const
{
    const float scale = 255.0f;
    PackedColor packed;
    packed.bytes.first = (int)(mColor.z * scale);
    packed.bytes.second = (int)(mColor.y * scale);
    packed.bytes.third = (int)(mColor.x * scale);
    packed.bytes.fourth = (int)(mColor.w * scale);
    return packed.word;
}

#include "gc/exception/positioniterator.cpp"

// The runner slot for a base: 10, 11 and 12 for first, second and third, 18 for home and 9, the
// batter, for no base.
int BaseToRunnerSlot(int base)
{
    int slot = 9;
    switch (base) {
    case -1:
        break;
    case 0:
        slot = 10;
        break;
    case 1:
        slot = 11;
        break;
    case 2:
        slot = 12;
        break;
    case 3:
        slot = 18;
        break;
    }
    return slot;
}

// The base a runner slot stands for: 0 to 3 for slots 10 to 13, and -1 for the batter or any
// other slot.
int RunnerSlotToBase(int slot)
{
    switch (slot) {
    case 9:
        return -1;
    case 10:
        return 0;
    case 11:
        return 1;
    case 12:
        return 2;
    case 13:
        return 3;
    }
    return -1;
}

// The base after this one. Home is the last.
int NextBase(int base)
{
    int next = base + 1;
    return next > 3 ? 3 : next;
}

// First, second, third and home, in inches with home plate near the origin.
static const COORD3 kBasePositions[4] = {
    {7.5f, 0.0f, 1072.5f},
    {1080.0f, 0.0f, 1080.0f},
    {1072.5f, 0.0f, 7.5f},
    {7.5f, 0.0f, 7.5f},
};

// Where a base is on the field. Anything that is not a base gives home plate.
COORD3 GetBasePosition(int base)
{
    if ((unsigned int)base < 4)
        return kBasePositions[base];
    return kBasePositions[3];
}

// The field position for a position code from the player database: the codes above the nine
// fielders and the designated hitter stand for a reserve pitcher, outfielder and infielder.
int DatabasePositionToFieldPosition(int code)
{
    if (code <= 9)
        return code;
    if (code == 10)
        return 0;
    return code == 11 ? 7 : 2;
}

inline COORD3 operator-(const COORD3& a, const COORD3& b)
{
    COORD3 r;
    r.x = a.x - b.x;
    r.y = a.y - b.y;
    r.z = a.z - b.z;
    return r;
}

// Squared length on the ground, without the height.
inline float HorizontalLengthSquared(COORD3 v)
{
    return v.x * v.x + v.z * v.z;
}

// Squared distance on the ground from a player to a base.
float DistanceSquaredToBase(cPlayer* runner, int base)
{
    return HorizontalLengthSquared(GetBasePosition(base) - runner->GetPosition());
}

// The base nearest a point on the field, and its squared distance if the caller wants it.
int FindNearestBase(COORD3 position, float* distanceSquared)
{
    int nearest = -1;
    float distance;
    float best = 144000000.0f;
    for (int base = 0; base < 4; ++base) {
        distance = HorizontalLengthSquared(position - GetBasePosition(base));
        if (distance < best) {
            best = distance;
            nearest = base;
        }
    }
    if (distanceSquared)
        *distanceSquared = best;
    return nearest;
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
            fn_8000C674(0, 26, "*buf overrun in cGCFileReader::SkipTo()*");
        }
    } while (strcmp(line, marker) != 0);
}

// Positions a new map reader at the initial linker table marker.
cMapFile::cMapFile() {
    Open("mvp.map");
    SkipTo("00000000 00000000     1 .comment");
}

// Restarts the map scan at the beginning of the disc file.
void cMapFile::Reopen() {
    Open("mvp.map");
}

// Extracts the hexadecimal start and size fields and the following symbol text.
bool cMapFile::GetLine(char* address, char* hexSize, char* name) {
    address[0] = 0;
    hexSize[0] = 0;
    name[0] = 0;
    bool atEnd = !ReadLine(mLine, sizeof(mLine));
    int length = strlen(mLine);
    if (length >= (int)sizeof(mLine)) {
        fn_8000C674(0, 26, "** buf overrun in cMapFile::GetLine() **");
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

#include "gc/exception/ddtrap.cpp"
