// debug_all.cpp: the debug menu, and helpers that EA built into the same object: dates, curves, sorting
// and the lists of what is animated or drawn. The names of the folder and of the file are ours: EA's are
// not in the binary (docs/filemap.md "The remaining game objects").
#include "common/ai/general/fieldpoints.h"
#include "common/assetmanager/assetmanager.h"
#include "common/deleteandclear.h"
#include "gamelib/corelib/texttoken.h"
#include "gamelib/gamelib.h"
#include "realcore/realmem.h"
#include "common/sortbykeys.h"
#include "common/debug/unk_80329908.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// What the debug menu's lines for the pitch target and for a hit's spin go back to: zero.
COORD2 gDefaultPitchTarget = gZeroCoord2;
COORD3 gDefaultHitSpin = gZeroCoord3;

#include "common/animation/animclients.cpp"

// How far apart SortByKeys compares records in each pass.
extern const unsigned int kSortGaps[62];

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
Unk80329908::Unk80329908()
{
    mObject = 0;
}

// Lets go of the object.
Unk80329908::~Unk80329908()
{
    DELETE_AND_CLEAR(mObject);
}

// The only one there is, made the first time that it is asked for.
Unk80329908* Unk80329908::Get()
{
    if (!sInstance)
        sInstance = new ((cMemHeap*)0) Unk80329908;
    return sInstance;
}

// Keeps the object going, or lets go of it once it has finished.
void Unk80329908::Update()
{
    if (mObject) {
        if (mObject->Unk80329AE4() && mObject->mState != 11) {
            mObject->Unk80329AE0();
        } else {
            delete mObject;
            mObject = 0;
            Unk80329AA8();
        }
    }
}

// Lets go of the only one there is.
void Unk80329908::Destroy()
{
    DELETE_AND_CLEAR(sInstance);
}

// Nothing is left of what it did.
void Unk80329908::Unk80329AA8()
{
}

// Clears one of its numbers. No object of the class is ever made on this console.
Unk80329AAC::~Unk80329AAC()
{
    mUnk23674 = 0;
}

// Nothing is left of what it did.
void Unk80329AAC::Unk80329AE0()
{
}

// Nothing is ever going on.
int Unk80329AAC::Unk80329AE4()
{
    return 0;
}

// Shared storage for one delimiter-separated token, valid until the next read.
extern char gDelimitedToken[128];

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
#include "common/curves.cpp"
#include "common/stateregistry.cpp"

extern bool gDrawFPSCounter;

// Byte counts maintained by the platform heap sampler.
extern unsigned int lbl_80621588;
extern unsigned int lbl_8062158C;
extern unsigned int lbl_80621590;
extern unsigned int lbl_80621594;
extern unsigned int lbl_80621598;
extern unsigned int lbl_8062159C;
extern unsigned int lbl_806215A0;
extern unsigned int lbl_806215A4;
extern unsigned int lbl_806215A8;
extern unsigned int lbl_806215AC;
extern unsigned int lbl_806215B0;
extern unsigned int lbl_806215B4;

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

// Samples the default, main and front-end heaps, avoiding a repeated main-heap sample.
extern "C" void UpdateHeapFreeSpaceSamples()
{
    if (gDrawFPSCounter) {
        SampleHeapFreeSpace(0, &lbl_80621588, &lbl_8062158C, &lbl_80621590, &lbl_80621594);
        if (gMainHeap != gMenuHeap) {
            SampleHeapFreeSpace(reinterpret_cast<int>(gMainHeap), &lbl_80621598, &lbl_8062159C,
                                &lbl_806215A0, &lbl_806215A4);
        }
        if (gMenuHeap) {
            SampleHeapFreeSpace(reinterpret_cast<int>(gMenuHeap), &lbl_806215A8, &lbl_806215AC,
                                &lbl_806215B0, &lbl_806215B4);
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
    return lbl_80621588 / 1024;
}

// The default heap's last sampled largest free block, in KiB.
extern "C" unsigned int GetDefaultHeapLargestFreeBlockKiB()
{
    return lbl_8062158C / 1024;
}

// The default heap's lowest tracked total free space, in KiB.
extern "C" unsigned int GetDefaultHeapMinimumFreeKiB()
{
    return lbl_80621590 / 1024;
}

// The default heap's lowest tracked largest free block, in KiB.
extern "C" unsigned int GetDefaultHeapMinimumLargestFreeBlockKiB()
{
    return lbl_80621594 / 1024;
}

// The main heap's lowest tracked total free space, in KiB.
extern "C" unsigned int GetMainHeapMinimumFreeKiB()
{
    return lbl_806215A0 / 1024;
}

// The main heap's lowest tracked largest free block, in KiB.
extern "C" unsigned int GetMainHeapMinimumLargestFreeBlockKiB()
{
    return lbl_806215A4 / 1024;
}

// The main heap's last sampled total free space, in KiB.
extern "C" unsigned int GetMainHeapFreeKiB()
{
    return lbl_80621598 / 1024;
}

// The main heap's last sampled largest free block, in KiB.
extern "C" unsigned int GetMainHeapLargestFreeBlockKiB()
{
    return lbl_8062159C / 1024;
}

// The front-end heap's lowest tracked total free space, in KiB.
extern "C" unsigned int GetFrontendHeapMinimumFreeKiB()
{
    return lbl_806215B0 / 1024;
}

// The front-end heap's lowest tracked largest free block, in KiB.
extern "C" unsigned int GetFrontendHeapMinimumLargestFreeBlockKiB()
{
    return lbl_806215B4 / 1024;
}

// The front-end heap's last sampled total free space, in KiB.
extern "C" unsigned int GetFrontendHeapFreeKiB()
{
    return lbl_806215A8 / 1024;
}

// The front-end heap's last sampled largest free block, in KiB.
extern "C" unsigned int GetFrontendHeapLargestFreeBlockKiB()
{
    return lbl_806215AC / 1024;
}

// The text of the last message for the programmers, and the function that shows it.
extern char gDebugMessage[1024];
extern int (*gDiagnosticPrinter)(const char*);

// Would tell the programmers how far the game has got. Nothing is left of it.
extern "C" void TraceProgress(const char* text)
{
}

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
    if (gDebugEnabled) {
        if (format) {
            va_list args;
            va_start(args, format);
            vsprintf(gDebugMessage, format, args);
            va_end(args);
        } else {
            gDebugMessage[0] = '\0';
        }
        if (gDiagnosticPrinter)
            gDiagnosticPrinter(gDebugMessage);
    }
    return 0;
}
