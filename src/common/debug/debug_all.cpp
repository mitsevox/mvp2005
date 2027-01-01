// debug_all.cpp: the debug menu, and helpers that EA built into the same object: dates, curves, sorting
// and the lists of what is animated or drawn. The names of the folder and of the file are ours: EA's are
// not in the binary (docs/filemap.md "The remaining game objects").
#include "common/main/tp.h"
#include "common/script/scriptrequest.h"
#include "common/script/scriptrecord.h"
#include "common/assetmanager/resource_model_banks.h"
#include "common/render/stadiumrender.h"
#include "common/animation/animationmarkers.h"
#include "common/database/ingamedata/ingameteam.h"
#include "gamelib/animlib/animgraph.h"
#include "common/ai/general/fieldpoints.h"
#include "common/debug/debughitpage.h"
#include "common/debug/debugpages.h"
#include "common/camera/camerasettings.h"
#include "common/assetmanager/assetmanager.h"
#include "common/deleteandclear.h"
#include "gamelib/corelib/texttoken.h"
#include "gamelib/gamelib.h"
#include "gamelib/gamelibhooks.h"
#include "realcore/realmem.h"
#include "common/sortbykeys.h"
#include "common/debug/unusedobject.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// What the debug menu's lines for the pitch target and for a hit's spin go back to: zero.
COORD2 gDefaultPitchTarget = gZeroCoord2;
COORD3 gDefaultHitSpin = gZeroCoord3;

#include "common/animation/animclients.cpp"

// How far apart SortByKeys compares records in each pass.
static const unsigned int kSortGaps[62] = {
    1, 1, 2, 3, 4, 5, 6, 7, 8, 11, 13, 17, 23, 29, 37, 47, 61, 79, 103, 131, 167, 216, 277, 353, 449, 577,
    739, 947, 1213, 1553, 1987, 2543, 3259, 4166, 5333, 6829, 8741, 11177, 14310, 18313, 23431, 29989,
    38371, 49103, 62827, 80407, 102881, 131648, 168463, 215573, 275840, 352973, 451669, 577957, 739560,
    946346, 1210949, 1549547, 1982809, 2537202, 3246624, 0x7FFFFFFF,
};

// Puts records in rising order of their key, by comparing ones far apart first and then closer and
// closer. The distances start at 1, 1, 2 and 3 and grow to about 1.28 times the one before; the last
// is a stop above any count. With useSecondKey, records with the same key are ordered by the second
// one.
void SortByKeys(SortRecord* records, unsigned int count, int useSecondKey)
{
    SortRecord record;
    const float kPassEnd = 0.27960494f;
    unsigned int swaps;
    do {
        int gap = 0;
        swaps = 0;
        unsigned int fewSwaps = (unsigned int)(count * kPassEnd);
        while (kSortGaps[gap] < count)
            ++gap;
        do {
            if (swaps <= fewSwaps)
                --gap;
            if (gap < 0)
                gap = 0;
            swaps = 0;
            unsigned int distance = kSortGaps[gap];
            for (unsigned int i = 0; i < count - distance; ++i) {
                SortRecord* low = &records[i];
                SortRecord* high = &records[i + distance];
                if (low->mKey > high->mKey) {
                    ++swaps;
                    record = *low;
                    *low = *high;
                    *high = record;
                } else if (useSecondKey == 1 && low->mKey == high->mKey && low->mSecondKey > high->mSecondKey) {
                    ++swaps;
                    record = *low;
                    *low = *high;
                    *high = record;
                }
            }
        } while (gap != 0);
    } while (swaps != 0);
}

// Starts with nothing to look after.
cUnusedObjectOwner::cUnusedObjectOwner()
{
    mObject = 0;
}

// Lets go of the object.
cUnusedObjectOwner::~cUnusedObjectOwner()
{
    DELETE_AND_CLEAR(mObject);
}

cUnusedObjectOwner* cUnusedObjectOwner::sInstance = 0;

// The only one there is, made the first time that it is asked for.
cUnusedObjectOwner* cUnusedObjectOwner::Get()
{
    if (!sInstance)
        sInstance = new ((cMemHeap*)0) cUnusedObjectOwner;
    return sInstance;
}

// Keeps the object going, or lets go of it once it has finished.
void cUnusedObjectOwner::Update()
{
    if (mObject) {
        if (mObject->IsBusy() && mObject->mState != 11) {
            mObject->Update();
        } else {
            delete mObject;
            mObject = 0;
            OnObjectGone();
        }
    }
}

// Lets go of the only one there is.
void cUnusedObjectOwner::Destroy()
{
    DELETE_AND_CLEAR(sInstance);
}

// Nothing is left of what it did.
void cUnusedObjectOwner::OnObjectGone()
{
}

// Clears one of its numbers. No object of the class is ever made on this console.
cUnusedObject::~cUnusedObject()
{
    mUnk23674 = 0;
}

// Nothing is left of what it did.
void cUnusedObject::Update()
{
}

// Nothing is ever going on.
int cUnusedObject::IsBusy()
{
    return 0;
}

// Shared storage for one delimiter-separated token, valid until the next read.
char gDelimitedToken[128];

// Returns the trimmed token in shared storage when the input has room to advance past it.
extern "C" void ReadDelimitedToken(const char** cursor, const char** text, unsigned int* remaining, char separator)
{
    *text = 0;
    int length = 0;
    CopyToken(*cursor, *remaining, gDelimitedToken, sizeof(gDelimitedToken), separator, &length);
    if ((unsigned int)length < *remaining) {
        ShiftToGraphicText(gDelimitedToken, length, 0);
        *cursor = *cursor + length + 1;
        *remaining -= length + 1;
        *text = gDelimitedToken;
    } else {
        *remaining = 0;
    }
}

// Reads a float when a token is available. The returned status is always success.
extern "C" int ReadDelimitedFloat(const char** cursor, unsigned int* remaining, float* value, char separator)
{
    int length = 0;
    CopyToken(*cursor, *remaining, gDelimitedToken, sizeof(gDelimitedToken), separator, &length);
    if ((unsigned int)length < *remaining) {
        ShiftToGraphicText(gDelimitedToken, length, 0);
        *value = atof(gDelimitedToken);
        *cursor = *cursor + length + 1;
        *remaining -= length + 1;
    } else {
        *remaining = 0;
    }
    return 1;
}

// Reports whether the parsed integer fits the inclusive limits, after storing the parsed value.
extern "C" int ReadDelimitedIntInRange(const char** cursor, unsigned int* remaining, int* value,
                                      int minimum, int maximum, char separator)
{
    int length = 0;
    CopyToken(*cursor, *remaining, gDelimitedToken, sizeof(gDelimitedToken), separator, &length);
    int valid = 1;
    if ((unsigned int)length < *remaining) {
        ShiftToGraphicText(gDelimitedToken, length, 0);
        *value = atoi(gDelimitedToken);
        if (*value < minimum || *value > maximum)
            valid = 0;
        *cursor = *cursor + length + 1;
        *remaining -= length + 1;
    } else {
        *remaining = 0;
    }
    return valid;
}

// Publishes the parsed unsigned value only inside the inclusive limits.
extern "C" int ReadDelimitedUnsignedInRange(const char** cursor, unsigned int* remaining, unsigned int* value,
                                           unsigned int minimum, unsigned int maximum, char separator)
{
    int length = 0;
    CopyToken(*cursor, *remaining, gDelimitedToken, sizeof(gDelimitedToken), separator, &length);
    int valid = 1;
    if ((unsigned int)length < *remaining) {
        ShiftToGraphicText(gDelimitedToken, length, 0);
        unsigned int number = atoi(gDelimitedToken);
        if (number < minimum || number > maximum)
            valid = 0;
        else
            *value = number;
        *cursor = *cursor + length + 1;
        *remaining -= length + 1;
    } else {
        *remaining = 0;
    }
    return valid;
}

// Loads a packed archive entry into the caller's buffer slot when the path exists.
extern "C" int LoadArchiveBuffer(const char* path, void** bytes, unsigned int* length)
{
    if (!ResourceFileExists(path, 0))
        return 0;
    *bytes = LoadResource(path, 0x500, 14, (int*)length);
    return 1;
}

// Releases a loaded archive buffer and returns success to its caller.
extern "C" int ReleaseArchiveBuffer(void* bytes)
{
    MEM_free(bytes);
    return 1;
}

#include "common/calendar.cpp"
#include "common/debug/battingpages.cpp"
#include "common/debug/debugmenu.cpp"
#include "common/debug/debugpages.cpp"
#include "common/debug/stadiumpages.cpp"
#include "common/curves.cpp"
#include "common/stateregistry.cpp"
#include "gc/exception/gameglobals.h"

// Samples both free-space measures and records a new low for either one.
extern "C" void SampleHeapFreeSpace(int memoryClass, unsigned int* freeBytes, unsigned int* largestBlock,
                                    unsigned int* minimumFree, unsigned int* minimumLargest)
{
    *freeBytes = MEM_totalunused(memoryClass);
    if (*freeBytes < *minimumFree) {
        *minimumFree = *freeBytes;
    }
    *largestBlock = MEM_largestunused(memoryClass);
    if (*largestBlock < *minimumLargest) {
        *minimumLargest = *largestBlock;
    }
}

// The options file.
cIniFile* gIniFile = 0;
const char* gUnusedNoneText = "None";
// What is free in the default heap, the main heap and the front end's: all of it, the largest block,
// and the least that each has been. The lows start at 500 MB.
unsigned int gDefaultHeapFree = 0;
unsigned int gDefaultHeapLargestFree = 0;
unsigned int gDefaultHeapMinimumFree = 500 * 1024 * 1024;
unsigned int gDefaultHeapMinimumLargestFree = 500 * 1024 * 1024;
unsigned int gMainHeapFree = 0;
unsigned int gMainHeapLargestFree = 0;
unsigned int gMainHeapMinimumFree = 500 * 1024 * 1024;
unsigned int gMainHeapMinimumLargestFree = 500 * 1024 * 1024;
unsigned int gFrontendHeapFree = 0;
unsigned int gFrontendHeapLargestFree = 0;
unsigned int gFrontendHeapMinimumFree = 500 * 1024 * 1024;
unsigned int gFrontendHeapMinimumLargestFree = 500 * 1024 * 1024;

// Samples the default, main and front-end heaps, avoiding a repeated main-heap sample.
extern "C" void UpdateHeapFreeSpaceSamples()
{
    if (gDrawFPSCounter) {
        SampleHeapFreeSpace(0, &gDefaultHeapFree, &gDefaultHeapLargestFree, &gDefaultHeapMinimumFree,
                            &gDefaultHeapMinimumLargestFree);
        if (cMemHeap::sMain != gMenuHeap) {
            SampleHeapFreeSpace(reinterpret_cast<int>(cMemHeap::sMain), &gMainHeapFree, &gMainHeapLargestFree,
                                &gMainHeapMinimumFree, &gMainHeapMinimumLargestFree);
        }
        if (gMenuHeap) {
            SampleHeapFreeSpace(reinterpret_cast<int>(gMenuHeap), &gFrontendHeapFree, &gFrontendHeapLargestFree,
                                &gFrontendHeapMinimumFree, &gFrontendHeapMinimumLargestFree);
        }
    }
}

// Refreshes the heap diagnostics after a resource operation.
extern "C" void RefreshHeapFreeSpaceSamples()
{
    UpdateHeapFreeSpaceSamples();
}

// The default heap's last sampled total free space, in KiB.
extern "C" unsigned int GetDefaultHeapFreeKiB()
{
    return gDefaultHeapFree / 1024;
}

// The default heap's last sampled largest free block, in KiB.
extern "C" unsigned int GetDefaultHeapLargestFreeBlockKiB()
{
    return gDefaultHeapLargestFree / 1024;
}

// The default heap's lowest tracked total free space, in KiB.
extern "C" unsigned int GetDefaultHeapMinimumFreeKiB()
{
    return gDefaultHeapMinimumFree / 1024;
}

// The default heap's lowest tracked largest free block, in KiB.
extern "C" unsigned int GetDefaultHeapMinimumLargestFreeBlockKiB()
{
    return gDefaultHeapMinimumLargestFree / 1024;
}

// The main heap's lowest tracked total free space, in KiB.
extern "C" unsigned int GetMainHeapMinimumFreeKiB()
{
    return gMainHeapMinimumFree / 1024;
}

// The main heap's lowest tracked largest free block, in KiB.
extern "C" unsigned int GetMainHeapMinimumLargestFreeBlockKiB()
{
    return gMainHeapMinimumLargestFree / 1024;
}

// The main heap's last sampled total free space, in KiB.
extern "C" unsigned int GetMainHeapFreeKiB()
{
    return gMainHeapFree / 1024;
}

// The main heap's last sampled largest free block, in KiB.
extern "C" unsigned int GetMainHeapLargestFreeBlockKiB()
{
    return gMainHeapLargestFree / 1024;
}

// The front-end heap's lowest tracked total free space, in KiB.
extern "C" unsigned int GetFrontendHeapMinimumFreeKiB()
{
    return gFrontendHeapMinimumFree / 1024;
}

// The front-end heap's lowest tracked largest free block, in KiB.
extern "C" unsigned int GetFrontendHeapMinimumLargestFreeBlockKiB()
{
    return gFrontendHeapMinimumLargestFree / 1024;
}

// The front-end heap's last sampled total free space, in KiB.
extern "C" unsigned int GetFrontendHeapFreeKiB()
{
    return gFrontendHeapFree / 1024;
}

// The front-end heap's last sampled largest free block, in KiB.
extern "C" unsigned int GetFrontendHeapLargestFreeBlockKiB()
{
    return gFrontendHeapLargestFree / 1024;
}

// The function that shows a message for the programmers.
extern int (*gDiagnosticPrinter)(const char*);

// Would tell the programmers how far the game has got. Nothing is left of it.
extern "C" void TraceProgress(const char* text)
{
}

// Sizes of blocks, and two sets of numbers that use them (gamelibhooks.h).
const cAptBlockSize gAptBlockSizes[14] = {
    {4, 900, 900, 2000},
    {8, 200, 200, 8000},
    {12, 5000, 5000, 1000},
    {16, 11500, 11500, 4000},
    {20, 3500, 3500, 4000},
    {24, 3000, 3000, 4000},
    {32, 5000, 5000, 2000},
    {64, 5500, 5500, 400},
    {128, 2700, 2700, 424},
    {256, 120, 120, 22},
    {512, 90, 90, 32},
    {1024, 30, 30, 10},
    {1536, 15, 15, 3},
    {2048, 15, 15, 5},
};
const cAptSettings gAptSettings1 = {"Apt", 0x401000, 0x800000, 1024, 0, 1, 0xE0000, gAptBlockSizes};
const cAptSettings gAptSettings2 = {"Apt", 0x1C0000, 0x400000, 1024, -1, 1, 0xE0000,
                                    gAptBlockSizes};
const cAptExtraSettings gAptExtraSettings1 = {0, 0, 0, 0};
const cAptExtraSettings gAptExtraSettings2 = {0, 0, 0, 0};

// The age in years on a day of someone born on another.
extern "C" int GetAgeOnDay(int birthDay, int day)
{
    const float kDaysPerYear = 365.25f;
    return (int)((day - birthDay + 1) / kDaysPerYear);
}

// The age in years on March 26, 2005, before the season starts.
extern "C" int GetAgeBeforeSeason(int birthDay)
{
    int day = 0;
    PackedCalendarDate date;
    date.month = 3;
    date.day = 26;
    date.year = 2005;
    day = GetDayNumber(date);
    return GetAgeOnDay(birthDay, day);
}

// Formats a line for the programmers and gives it to the function that shows it. Without a format the
// line is empty.
extern "C" int ReportDebugMessage(const char* format, ...)
{
    static char message[1024];
    if (gDebugEnabled) {
        if (format) {
            va_list args;
            va_start(args, format);
            vsprintf(message, format, args);
            va_end(args);
        } else {
            message[0] = '\0';
        }
        if (gDiagnosticPrinter)
            gDiagnosticPrinter(message);
    }
    return 0;
}
