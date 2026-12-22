#include "common/animation/animactor.h"
#include "common/assetmanager/assetmanager.h"
#include "common/spline.h"
#include "gamelib/corelib/texttoken.h"
#include "gamelib/gamelib.h"
#include "realcore/realmath.h"
#include "realcore/realmem.h"
#include "unk/animclientregistry.h"
#include "unk/calendar.h"
#include "unk/stringprefixlist.h"
#include "unk/stateregistry.h"

#include <stdlib.h>
#include <string.h>

extern int lbl_8061B88C;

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

// Records the registry that will handle a transition requested by this state.
void cRegistryState::SetRegistry(cStateRegistry* owner)
{
    mRegistry = owner;
}

// Requests a transition in the registry that owns this state.
void cRegistryState::Select(int id)
{
    mRegistry->Select(id);
}

// Adds a state at the end of the registration list and binds it to this owner.
void cStateRegistry::Append(cRegistryState* state)
{
    cRegistryState* last = 0;
    for (cRegistryState* entry = mHead; entry; entry = entry->mNext)
        last = entry;
    if (!last)
        mHead = state;
    else
        last->mNext = state;
    state->SetRegistry(this);
}

// Returns the first state registered for this key, or null if it is absent.
cRegistryState* cStateRegistry::Find(int id)
{
    for (cRegistryState* entry = mHead; entry; entry = entry->mNext) {
        if (id == entry->mId)
            return entry;
    }
    return 0;
}

// Gives the active state its update, if one has been selected.
void cStateRegistry::Update()
{
    if (mCurrent)
        mCurrent->Update();
}

// Ends the old state's activation before entering the replacement state, if any.
void cStateRegistry::SetCurrent(cRegistryState* state)
{
    if (mCurrent)
        mCurrent->Leave();
    mCurrent = state;
    if (mCurrent)
        mCurrent->Enter();
}

// Activates a state already resolved by the registry.
void cStateRegistry::Activate(cRegistryState* state)
{
    SetCurrent(state);
}

// Activates the registered state for this key. Missing keys leave the current state active.
void cStateRegistry::Select(int id)
{
    cRegistryState* next = Find(id);
    if (next)
        Activate(next);
}

// Releases the owned state list, detaching each state's list link before destruction.
void cStateRegistry::Clear()
{
    cRegistryState* entry = mHead;
    mHead = 0;
    while (entry) {
        cRegistryState* next = entry->mNext;
        entry->mNext = 0;
        delete entry;
        entry = next;
    }
}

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
    if (lbl_8061B88C) {
        SampleHeapFreeSpace(0, &lbl_80621588, &lbl_8062158C, &lbl_80621590, &lbl_80621594);
        if (gMainHeap != lbl_8061A5A8) {
            SampleHeapFreeSpace(reinterpret_cast<int>(gMainHeap), &lbl_80621598, &lbl_8062159C,
                                &lbl_806215A0, &lbl_806215A4);
        }
        if (lbl_8061A5A8) {
            SampleHeapFreeSpace(reinterpret_cast<int>(lbl_8061A5A8), &lbl_806215A8, &lbl_806215AC,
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

// Starts with no control points until a curve is loaded.
cSpline::cSpline() : mPoints(0), mCount(0)
{
}

// Releases the curve's control points before the owner is destroyed.
cSpline::~cSpline()
{
    Clear();
}

// Releases and clears the point array when the count is nonzero and the array is present.
void cSpline::Clear()
{
    if (mCount && mPoints) {
        delete[] mPoints;
        mCount = 0;
        mPoints = 0;
    }
}

// Reads a count followed by argument, value and tangent triples. A zero count preserves the curve.
void cSpline::Parse(const char* text, int size)
{
    char token[25];
    int length = 0;
    CopyToken(text, size, token, sizeof(token), '#', &length);
    int count = atoi(token);
    text += length + 1;
    if (count) {
        mCount = count;
        if (mPoints) {
            delete[] mPoints;
            mPoints = 0;
        }
        if (mCount) {
            mPoints = new ((cMemHeap*)((unsigned int)gMainHeap | 0x100)) cSplinePoint[mCount];
            for (int i = 0; i < mCount; ++i) {
                CopyToken(text, size, token, sizeof(token), ',', &length);
                float argument = atof(token);
                text += length + 1;
                CopyToken(text, size, token, sizeof(token), ',', &length);
                float value = atof(token);
                text += length + 1;
                CopyToken(text, size, token, sizeof(token), '#', &length);
                float tangent = atof(token);
                text += length + 1;
                mPoints[i].mArgument = argument;
                mPoints[i].mValue = value;
                mPoints[i].mTangent = tangent;
            }
        }
    }
}

// Interpolates between two scalar endpoints using their tangent values.
float InterpolateCubicHermite(float left, float right, float leftTangent, float rightTangent, float t)
{
    float t2 = t * t;
    float t3 = t2 * t;
    return (t3 + t3 - 3.0f * t2 + 1.0f) * left +
           (-2.0f * t3 + 3.0f * t2) * right +
           (t3 - (t2 + t2) + t) * leftTangent +
           (t3 - t2) * rightTangent;
}

class CubicHermiteSegment {
public:
    void Set(float left, float right, float leftTangent, float rightTangent);
    void Get(float& left, float& right, float& leftTangent, float& rightTangent) const;
    float Evaluate(float t) const;
    float EvaluateDerivative(float t) const;
    float EvaluateSecondDerivative(float t) const;

private:
    float mLeft;
    float mRight;
    float mLeftTangent;
    float mRightTangent;
};

// Stores the segment's two endpoint values followed by their two tangents.
void CubicHermiteSegment::Set(float left, float right, float leftTangent, float rightTangent)
{
    mLeft = left;
    mRight = right;
    mLeftTangent = leftTangent;
    mRightTangent = rightTangent;
}

// Returns the segment's endpoint values and tangents through four outputs.
void CubicHermiteSegment::Get(float& left, float& right, float& leftTangent, float& rightTangent) const
{
    left = mLeft;
    right = mRight;
    leftTangent = mLeftTangent;
    rightTangent = mRightTangent;
}

// Evaluates the segment at its local parameter.
float CubicHermiteSegment::Evaluate(float t) const
{
    float result;
    float t2 = t * t;
    float t3 = t2 * t;
    result = mLeft + t * mLeftTangent
           - t2 * (3.0f * (mLeft - mRight) + (mLeftTangent + mLeftTangent) + mRightTangent)
           + t3 * ((mLeft - mRight) + (mLeft - mRight) + mLeftTangent + mRightTangent);
    return result;
}

// Returns the slope in local segment parameter units.
float CubicHermiteSegment::EvaluateDerivative(float t) const
{
    float result;
    float t2 = t * t;
    result = mLeftTangent
           - (t + t) * (3.0f * (mLeft - mRight) + (mLeftTangent + mLeftTangent) + mRightTangent)
           + t2 * (3.0f * ((mLeft - mRight) + (mLeft - mRight) + mLeftTangent + mRightTangent));
    return result;
}

// Returns the change in slope in local segment parameter units.
float CubicHermiteSegment::EvaluateSecondDerivative(float t) const
{
    float result;
    result = -2.0f * (3.0f * (mLeft - mRight) + (mLeftTangent + mLeftTangent) + mRightTangent)
           + t * (6.0f * ((mLeft - mRight) + (mLeft - mRight) + mLeftTangent + mRightTangent));
    return result;
}

class VectorHermiteCurve {
public:
    void Reset(float relativeTolerance);
    COORD3 EvaluatePosition(float t) const;
    COORD3 EvaluateDerivative(float t) const;
    COORD3 EvaluateSecondDerivative(float t) const;
    void AppendPoint(const COORD3& point, const COORD3& tangent);
    void AppendCurve(const VectorHermiteCurve& curve);
    int SelectSegment(float* parameter) const;

private:
    int mPointCount;
    CubicHermiteSegment mX[3];
    CubicHermiteSegment mY[3];
    CubicHermiteSegment mZ[3];
    COORD3 mLastPoint;
    COORD3 mLastTangent;
    float mPreviousSearchStep;
    float mRelativeTolerance;
    float mMaxDistanceRatioSquared;
    float mMinDistanceRatioSquared;
};

// Empties the curve and initializes the relative bounds for its distance search.
void VectorHermiteCurve::Reset(float relativeTolerance)
{
    mPointCount = 0;
    mPreviousSearchStep = 0.0f;
    mRelativeTolerance = relativeTolerance;
    mMaxDistanceRatioSquared = (1.0f + relativeTolerance) * (1.0f + relativeTolerance);
    mMinDistanceRatioSquared = (1.0f - relativeTolerance) * (1.0f - relativeTolerance);
}

// Evaluates all three components at the segment parameter for t. The curve needs at least one segment.
COORD3 VectorHermiteCurve::EvaluatePosition(float t) const
{
    float parameter = t;
    int segment = SelectSegment(&parameter);
    COORD3 point;
    point.x = mX[segment].Evaluate(parameter);
    point.y = mY[segment].Evaluate(parameter);
    point.z = mZ[segment].Evaluate(parameter);
    return point;
}

// Evaluates the tangent vector at the requested curve parameter.
COORD3 VectorHermiteCurve::EvaluateDerivative(float t) const
{
    float parameter = t;
    int segment = SelectSegment(&parameter);
    COORD3 derivative;
    derivative.x = mX[segment].EvaluateDerivative(parameter);
    derivative.y = mY[segment].EvaluateDerivative(parameter);
    derivative.z = mZ[segment].EvaluateDerivative(parameter);
    return derivative;
}

// Evaluates how the tangent vector changes with the curve parameter.
COORD3 VectorHermiteCurve::EvaluateSecondDerivative(float t) const
{
    float parameter = t;
    int segment = SelectSegment(&parameter);
    COORD3 derivative;
    derivative.x = mX[segment].EvaluateSecondDerivative(parameter);
    derivative.y = mY[segment].EvaluateSecondDerivative(parameter);
    derivative.z = mZ[segment].EvaluateSecondDerivative(parameter);
    return derivative;
}

// Appends an endpoint and tangent. The caller supplies at most four points, spanning three segments.
void VectorHermiteCurve::AppendPoint(const COORD3& point, const COORD3& tangent)
{
    if (mPointCount > 0) {
        mX[mPointCount - 1].Set(mLastPoint.x, point.x, mLastTangent.x, tangent.x);
        mY[mPointCount - 1].Set(mLastPoint.y, point.y, mLastTangent.y, tangent.y);
        mZ[mPointCount - 1].Set(mLastPoint.z, point.z, mLastTangent.z, tangent.z);
    }
    mLastPoint = point;
    mLastTangent = tangent;
    ++mPointCount;
}

// Appends the other curve's first endpoint and each segment's right endpoint with their tangents.
void VectorHermiteCurve::AppendCurve(const VectorHermiteCurve& curve)
{
    int segmentCount = curve.mPointCount - 1;
    for (int i = 0; i < segmentCount; ++i) {
        COORD3 left;
        COORD3 right;
        COORD3 leftTangent;
        COORD3 rightTangent;
        curve.mX[i].Get(left.x, right.x, leftTangent.x, rightTangent.x);
        curve.mY[i].Get(left.y, right.y, leftTangent.y, rightTangent.y);
        curve.mZ[i].Get(left.z, right.z, leftTangent.z, rightTangent.z);
        if (i == 0) {
            AppendPoint(left, leftTangent);
        }
        AppendPoint(right, rightTangent);
    }
}

// Subtracts the selected segment index and bounds the remainder by the curve's point range.
int VectorHermiteCurve::SelectSegment(float* parameter) const
{
    int segment = (int)*parameter;
    int lastSegment = mPointCount - 2;
    segment = segment > lastSegment ? lastSegment : (segment < 0 ? 0 : segment);
    *parameter -= (float)segment;
    *parameter = *parameter > (float)(mPointCount - 1) ? (float)(mPointCount - 1)
               : (*parameter < 0.0f ? 0.0f : *parameter);
    return segment;
}

extern "C" cAnimClient* lbl_806E2A44[3];
extern "C" int lbl_806E2184[3][20];
extern "C" AnimClientRegistration lbl_806E2274[250];
extern "C" int lbl_806202EC;
extern "C" int lbl_806202F0;

extern "C" void RegisterAnimOwner(cAnimClient* client);

// A client of the given kind, listed with that kind unless it is 0.
cAnimClient::cAnimClient(int kind, void* owner) : mRegistrationKind(0)
{
    InitializeRegistration(kind, owner);
}

// A client of kind 19, for the classes that name no kind.
cAnimClient::cAnimClient(void* owner) : mRegistrationKind(0)
{
    InitializeRegistration(19, owner);
}

// Registers the owner and adds the client when its registration kind is nonzero.
void cAnimClient::InitializeRegistration(int kind, void* owner)
{
    RegisterAnimOwner(static_cast<cAnimClient*>(owner));
    mOwner = owner;
    if (kind && mRegistrationKind == 0) {
        RegisterKind(kind);
    }
}

// Takes the client off its list.
cAnimClient::~cAnimClient()
{
    if (mRegistrationKind) {
        Unregister();
    }
}

// Nonzero owner numbers count occupied slots. Zero denotes no owner.
extern "C" cAnimClient* GetRegisteredAnimOwner(int index)
{
    if (index == 0) {
        return 0;
    }
    int count = 0;
    for (int slot = 1; slot <= 2; ++slot) {
        cAnimClient* client = lbl_806E2A44[slot];
        if (client) {
            ++count;
        }
        if (count == index) {
            return client;
        }
    }
    return 0;
}

// Finds the owner's ordinal among occupied slots. An unknown owner has no ordinal.
extern "C" int GetRegisteredAnimOwnerIndex(cAnimClient* client)
{
    if (client == 0) {
        return 0;
    }
    int count = 0;
    for (int slot = 1; slot <= 2; ++slot) {
        cAnimClient* entry = lbl_806E2A44[slot];
        if (entry) {
            ++count;
        }
        if (entry == client) {
            return count;
        }
    }
    return -1;
}

// Gives an unlisted owner a free slot and registers its own animation client.
extern "C" void RegisterAnimOwner(cAnimClient* client)
{
    if (client && GetRegisteredAnimOwnerIndex(client) < 0) {
        int slot = 1;
        do {
            if (lbl_806E2A44[slot] == 0) {
                lbl_806E2A44[slot] = client;
                ++lbl_806202EC;
                client->InitializeRegistration(17, client);
                return;
            }
        } while (++slot <= 2);
    }
}

// Resolves an owner to its fixed table slot. The default owner uses slot zero.
extern "C" int FindAnimOwnerSlot(void* owner)
{
    if (owner == 0) {
        return 0;
    }
    for (int slot = 0; slot < 3; ++slot) {
        if (lbl_806E2A44[slot] == owner) {
            return slot;
        }
    }
    return -1;
}

// Checks the free-entry hint first, then wraps to the start of the registration table.
extern "C" int FindFreeAnimRegistration()
{
    for (int index = lbl_806202F0; index < 250; ++index) {
        if (lbl_806E2274[index].client == 0) {
            return index;
        }
    }
    for (int index = 0; index < 250; ++index) {
        if (lbl_806E2274[index].client == 0) {
            return index;
        }
    }
    return 0;
}

// Clears the owner's registration heads and removes its slot.
extern "C" void UnregisterAnimOwner(cAnimClient* client)
{
    if (client) {
        int slot = FindAnimOwnerSlot(client);
        client->Unregister();
        if (slot >= 0) {
            for (int kind = 0; kind < 20; ++kind) {
                lbl_806E2184[slot][kind] = 0;
            }
            lbl_806E2A44[slot] = 0;
            --lbl_806202EC;
        }
    }
}

// Shared storage for one delimiter-separated token, valid until the next read.
extern char lbl_80691D18[128];

// Returns the trimmed token in shared storage when the input has room to advance past it.
extern "C" void ReadDelimitedToken(const char** cursor, const char** text, unsigned int* remaining, char separator)
{
    *text = 0;
    int length = 0;
    CopyToken(*cursor, *remaining, lbl_80691D18, sizeof(lbl_80691D18), separator, &length);
    if ((unsigned int)length < *remaining) {
        ShiftToGraphicText(lbl_80691D18, length, 0);
        *cursor = *cursor + length + 1;
        *remaining -= length + 1;
        *text = lbl_80691D18;
    } else {
        *remaining = 0;
    }
}

// Reads a float when a token is available. The returned status is always success.
extern "C" int ReadDelimitedFloat(const char** cursor, unsigned int* remaining, float* value, char separator)
{
    int length = 0;
    CopyToken(*cursor, *remaining, lbl_80691D18, sizeof(lbl_80691D18), separator, &length);
    if ((unsigned int)length < *remaining) {
        ShiftToGraphicText(lbl_80691D18, length, 0);
        *value = atof(lbl_80691D18);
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
    CopyToken(*cursor, *remaining, lbl_80691D18, sizeof(lbl_80691D18), separator, &length);
    int valid = 1;
    if ((unsigned int)length < *remaining) {
        ShiftToGraphicText(lbl_80691D18, length, 0);
        *value = atoi(lbl_80691D18);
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
    CopyToken(*cursor, *remaining, lbl_80691D18, sizeof(lbl_80691D18), separator, &length);
    int valid = 1;
    if ((unsigned int)length < *remaining) {
        ShiftToGraphicText(lbl_80691D18, length, 0);
        unsigned int number = atoi(lbl_80691D18);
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

// Releases a loaded archive buffer and returns success to its caller.
extern "C" int ReleaseArchiveBuffer(void* bytes)
{
    MEM_free(bytes);
    return 1;
}

// Loads a packed archive entry into the caller's buffer slot when the path exists.
extern "C" int LoadArchiveBuffer(const char* path, void** bytes, unsigned int* length)
{
    if (!ResourceFileExists(path, 0))
        return 0;
    *bytes = fn_802B9300(path, 0x500, 14, (int*)length);
    return 1;
}

// Converts the record's hour and minute components to a count in minutes.
extern "C" int HoursAndMinutesToMinutes(HoursAndMinutes time)
{
    return time.hours * 60 + time.minutes;
}

// Applies the Gregorian century and four-century exceptions.
extern "C" int IsGregorianLeapYear(unsigned short year)
{
    if (year % 4 == 0) {
        if (year % 100 == 0)
            return year % 400 == 0;
        return 1;
    }
    return 0;
}

// Returns the Gregorian weekday with Sunday at zero. The input month is zero-based.
extern "C" int GregorianWeekday(int month, int day, int year)
{
    int monthNumber = month + 1;
    int adjustment = (14 - monthNumber) / 12;
    int adjustedYear = year - adjustment;
    int adjustedMonth = monthNumber + 12 * adjustment - 2;
    return (day + adjustedYear + adjustedYear / 4 - adjustedYear / 100 + adjustedYear / 400 +
            31 * adjustedMonth / 12) % 7;
}

// Finds the first requested weekday on or after the starting day, within seven days.
extern "C" int FindNextGregorianWeekday(int ordinalDay, int weekday)
{
    for (int offset = 0; offset <= 6; ++offset) {
        int day = ordinalDay + offset;
        PackedCalendarDate date = fn_80329FA0(day);
        int month = date.month;
        int dayOfMonth = date.day;
        int year = date.year;
        if (GregorianWeekday(month - 1, dayOfMonth, year) == weekday)
            return day;
    }
    return ordinalDay;
}

// Finds the first index in the current run of equivalent prefixes.
int cStringPrefixList::FirstInPrefix(int index) const
{
    while (index > 0) {
        int previous = index - 1;
        if (!HaveSamePrefix(previous, index)) {
            break;
        }
        index = previous;
    }
    return index;
}

// Finds the last index in the current run of equivalent prefixes.
int cStringPrefixList::LastInPrefix(int index) const
{
    while (index < mStringCount - 1) {
        int next = index + 1;
        if (!HaveSamePrefix(index, next)) {
            break;
        }
        index = next;
    }
    return index;
}

// The target selection helper applies callbacks after choosing the indexed string.
extern "C" void fn_8032F574(cStringPrefixList* list, int index);

// Publishes the current index only when the caller supplied a destination.
void cStringPrefixList::PublishSelection()
{
    if (mSelectionOutput) {
        *mSelectionOutput = mSelection;
    }
}

// Chooses the first string with the supplied key, leaving the selection alone on a miss.
void cStringPrefixList::SelectKey(int key)
{
    for (int index = 0; index < mStringCount; ++index) {
        if (mKeys[index] == key) {
            fn_8032F574(this, index);
            break;
        }
    }
}

extern const char* const* lbl_80691DC4;
extern "C" void fn_8035F8CC(const int* order, int* keys, int count);
extern "C" void fn_8035F95C(const int* order, const char** names, int count);

// Sorts indices by their associated strings without moving the strings during comparison.
int CompareStringIndices(const void* left, const void* right)
{
    const int first = *(const int*)left;
    const int second = *(const int*)right;
    return strcmp(lbl_80691DC4[first], lbl_80691DC4[second]);
}

// Applies the string order to both parallel arrays so keys remain paired with their names.
void SortNamedKeys(int* keys, const char** names, int count)
{
    int* order = new ((cMemHeap*)0x100) int[count];
    for (int index = 0; index < count; ++index) {
        order[index] = index;
    }
    lbl_80691DC4 = names;
    qsort(order, count, sizeof(int), CompareStringIndices);
    fn_8035F8CC(order, keys, count);
    fn_8035F95C(order, names, count);
    if (order) {
        delete[] order;
    }
}
