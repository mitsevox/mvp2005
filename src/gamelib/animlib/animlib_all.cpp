#include "gamelib/tunables.h"
#include "gamelib/gamelib.h"
#include "gamelib/gamelibhooks.h"
#include "gamelib/corelib/geometry.h"
#include "gamelib/corelib/hashtable.h"
#include "gamelib/corelib/texttoken.h"
#include "gamelib/animlib/animationprovider.h"
#include "gamelib/animlib/animinfo.h"
#include "gamelib/animlib/animgraph.h"
#include "gamelib/animlib/tuningtable.h"
#include "gamelib/animlib/warpslots.h"
#include "common/animation/animationevent.h"
#include "common/animation/animationwarp.h"
#include "common/animation/chooser.h"
#include "common/animation/sceneobject.h"
#include "common/clamp.h"
#include "eagl/eaglanim.h"
#include "eagl/skeleton.h"
#include "common/ai/player/player.h"
#include "realcore/realcodec/refpack.h"
#include "realcore/realfile/syncfile.h"
#include "realcore/realmem.h"
#include "string.h"

extern "C" {
float floorf(float x);
}

class cGameLoop;

// Called after a block that the library takes straight from a heap. A block for a heap that has a
// slot in the registry comes without the call.
void (*gAllocationHook)() = 0;
const char* gUnk8062424C = " #@ "; // nothing reads it

// The types of tuning record, and the settings of the one that is being registered.
int gTuningTypeCount = 0;
cTuningMemberRegistration* gTuningMembers = 0;
int gRegisteringTuningMembers = 0;
int gTuningTypeCacheStale = 1;
cTunablesList* gTunablesList = 0;
int gParsedTypeCount = 0; // how many record types the tables' files had
const char* gUnk80624268 = "Transform"; // nothing reads it

// What the game gives the library when it starts (gamelibhooks.h).
cTuningArchiveAccess* gTuningArchiveAccess = 0;
cGameLoop* gLibraryGameLoop = 0;
cCurveInterpolator* gCurveInterpolator = 0;
cAnimationProvider* gAnimationProvider = 0;
int gAnimationEndEvent = 1;
int gDefaultActionState = 0;
const char* gLibraryActionStateNames = 0;

// How many settings one tuning record can have, and how many records each table has room for.
int gTuningMemberCapacity = 1000;
int gDefaultTableCapacity = 0;
int gPrimaryTableCapacity = 0;
int gSecondaryTableCapacity = 0;
int gFallbackTableCapacity = 0;
int gCompanionTableCapacity = 0;

int lbl_806242A0 = 0;
bool gFrameNumberOnPreview = false;
const char* gStateGraphListName = "stategraph";
int gReleasingAlternateBank = 0;
// The events of an animation's start, its end and its exit.
unsigned int lbl_806242B0 = 0;
unsigned int lbl_806242B4 = 0;
unsigned int lbl_806242B8 = 0;
int gNodePlaceCount = 0; // how many of the noted places are in use
const char* gPairListDefaultToken = "*";

// Switches of the debug menu that show the still pose of all or a part of a player.
bool gForceBindPoseAll = false;
bool gForceBindPoseBody = false;
bool gForceBindPoseFace = false;
bool gForceBindPoseHands = false;

// The work poses of the two layers, and the hands' bones for both.
float* gWorkPoses[3] = {0, 0, 0};

// What the records are listed under: the hashes of their class names. The rest of the library's
// variables that are filled in at startup are with them.
unsigned int lbl_8069593C = HashString("cAnimInfo", 0);
COORD3 lbl_80695940 = gZeroCoord3;
int lbl_8069594C = HashString(gStateGraphListName, 0);
cChooseCache gChooseCache;
unsigned int lbl_8069595C = HashString("cConnection", 0);
unsigned int lbl_80695960 = HashString("cConduit", 0);
unsigned int lbl_80695964 = HashString("cTransition", 0);
unsigned int lbl_80695968 = HashString("cAnimation", 0);

// Where a node was in a frame of an animation, kept so that the animation need not be read again.
struct cNodePlace {
    cNodePlace() : mNext(0), mNode(-1) {}
    ~cNodePlace() {}

    enum { kCount = 1400 }; // how many places are noted at most

    void SetHeading(float heading) { mHeading = (signed char)(heading * (127.0f / 3.14159265f)); }
    float GetHeading() const { return mHeading * (3.14159265f / 127.0f); }

    short mNext;            // 0x0 the animation's next one, -1 at the end
    short mFrame;           // 0x2
    signed char mNode;      // 0x4 -1 for a free one
    signed char mHeading;   // 0x5
    signed char mHeight;    // 0x6 in inches
    short mX;               // 0x8
    short mZ;               // 0xA
};
cNodePlace lbl_8069596C[cNodePlace::kCount];

unsigned int lbl_80699B0C = HashString("cState", 0);
unsigned int lbl_80699B10 = HashString("cSubContainer", 0);
// The bones that each layer of a pose moves.
EAGLAnim::BoneMask lbl_80699B14[4];

unsigned int ParsePairs(char* text, int size, cHashTable** map, int keyedPairs,
                        const char* listType, const char* defaultToken);

cTunables* cTunables::sTypes[kMaxTypes];
extern int lbl_806EFC10;
extern unsigned int lbl_806EFC14;
extern const char* lbl_806EFC18;
extern const char lbl_806057C4[];
extern const char lbl_806057E0[];
extern const char lbl_806057F8[];
extern const char lbl_80605808[];
extern const char lbl_80605814[];
extern const char lbl_80605830[];
extern const char lbl_80605CEC[];
extern const float lbl_806059CC;
extern const char lbl_806059D0[], lbl_806059D8[], lbl_806059E0[], lbl_806059E8[];
extern const char lbl_806059EC[], lbl_806059F0[], lbl_806059FC[];
extern const char lbl_80605A04[], lbl_80605A0C[];
extern const char lbl_80605BB0[], lbl_80605BB8[], lbl_80605BBC[], lbl_80605BCC[];
extern const char lbl_80605BD0[], lbl_80605BDC[], lbl_80605BE8[], lbl_80605BF0[];
extern const char lbl_80605C00[], lbl_80605C0C[], lbl_80605C14[], lbl_80605C24[];
extern const char lbl_80605C30[], lbl_80605C44[];
extern const float lbl_80605BFC;
extern const char lbl_80605C50[], lbl_80605C5C[], lbl_80605C6C[], lbl_80605C7C[];
extern const char lbl_80605CAC[], lbl_80605CB8[], lbl_80605CBC[];
extern const char lbl_80605CC8[], lbl_80605CD4[], lbl_80605CE0[];

COORD4 cWarpObject::sLeftEyeTurn;
COORD4 cWarpObject::sHatTurn;
// How many numbers a pose has, and how many groups of four they make.
extern int lbl_806EFC1C;
extern int lbl_806EFC20;
extern EAGL::Transform EAGLAnimationBuffer[90];

int LookupTuningType(unsigned int typeId);
float QuaternionRoll(const cQuat& rotation);
COORD3 QuaternionToAngles(const cQuat& rotation);
void ClearTuningRegistrations();
void RegisterTuningType(cTunables* record, const char* name);
void RegisterTuningType(cTunables* record, unsigned int typeId);
void RecordTuningMember(const char*, int type, const char*, const char* name,
                        void* value, const char* options, const char*, int length);
void RecordTuningGroupStart(const char*, const char* group);
void RecordTuningGroupEnd(const char*, const char* group);
float FindTransition(cTunables** connections, int count, cAnimInfo* info, unsigned int animName,
                    float last, float fraction, cAnimationConnection** connection,
                    cTransition** transition);
cTransition* FindBlendTransition(cAnimationConnection* connection, cAnimInfo* info,
                                 unsigned int animName, float last, float fraction);

// A quaternion that is kept as four plain numbers, for the functions that take a cQuat. The result
// is the function's own copy, so it only lasts for the call it is passed to.
inline const cQuat& AsQuat(COORD4 quat)
{
    return *(cQuat*)&quat;
}

// How long a vector is.
inline float Magnitude(const COORD3& v)
{
    float squared = v.x * v.x + v.y * v.y + v.z * v.z;
    return sqrtf(squared);
}

// The turn that is b followed by a.
inline void MultiplyTurns(const COORD4& a, const COORD4& b, COORD4* turn)
{
    turn->x = a.x * b.w - a.y * b.z + a.z * b.y + a.w * b.x;
    turn->y = a.x * b.z + a.y * b.w - a.z * b.x + a.w * b.y;
    turn->z = -a.x * b.y + a.y * b.x + a.z * b.w + a.w * b.z;
    turn->w = -a.x * b.x - a.y * b.y - a.z * b.z + a.w * b.w;
}

// How alike two turns are: 1 for the same one, and below 0 when one of them goes the long way
// round.
inline float DotProduct(const COORD4& a, const COORD4& b)
{
    return a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
}

// Mixes two rotations, going the short way round, and makes the result a unit quaternion again.
inline void BlendTurns(const COORD4& from, const COORD4& to, float t, COORD4* result)
{
    float dot; // Not used.
    float fraction = t;
    float scale;
    if (DotProduct(from, to) > 0.0f) {
        result->x = from.x + fraction * (to.x - from.x);
        result->y = from.y + fraction * (to.y - from.y);
        result->z = from.z + fraction * (to.z - from.z);
        result->w = from.w + fraction * (to.w - from.w);
    } else {
        result->x = from.x - fraction * (to.x + from.x);
        result->y = from.y - fraction * (to.y + from.y);
        result->z = from.z - fraction * (to.z + from.z);
        result->w = from.w - fraction * (to.w + from.w);
    }
    float lengthSquared = result->x * result->x + result->y * result->y + result->z * result->z +
                          result->w * result->w;
    scale = 1.0f / sqrtf(lengthSquared);
    result->x *= scale;
    result->y *= scale;
    result->z *= scale;
    result->w *= scale;
}

// A turn to a heading, in radians.
inline void MakeHeadingTurn(COORD4* turn, float heading)
{
    float half = heading * 0.5f;
    turn->x = turn->z = 0.0f;
    turn->y = sinf(half);
    turn->w = cosf(half);
}

// A turn by an angle around an axis of any length.
inline void MakeAxisTurn(const COORD3& axis, float angle, COORD4* turn)
{
    float scale = sinf(angle * 0.5f) / Magnitude(axis);
    turn->x = scale * axis.x;
    turn->y = scale * axis.y;
    turn->z = scale * axis.z;
    turn->w = cosf(angle * 0.5f);
}

// Turns a vector by a quaternion of length one.
inline void TurnVector(const COORD4& q, const COORD3& v, COORD3* turned)
{
    float s = 2.0f;
    float xs = q.x * s;
    float ys = q.y * s;
    float zs = q.z * s;
    float wx = q.w * xs;
    float wy = q.w * ys;
    float wz = q.w * zs;
    float xx = q.x * xs;
    float xy = q.x * ys;
    float xz = q.x * zs;
    float yy = q.y * ys;
    float yz = q.y * zs;
    float zz = q.z * zs;
    turned->x = v.x * (1.0f - (yy + zz)) + v.y * (xy - wz) + v.z * (xz + wy);
    turned->y = v.x * (xy + wz) + v.y * (1.0f - (xx + zz)) + v.z * (yz - wx);
    turned->z = v.x * (xz - wy) + v.y * (yz + wx) + v.z * (1.0f - (xx + yy));
}

// A bone's place in a pose: its scale, its rotation as a quaternion and its position, each in
// four of the twelve numbers.
inline void SetBoneScale(float* pose, int bone, const COORD3& scale)
{
    pose += bone * 12;
    pose[0] = scale.x;
    pose[1] = scale.y;
    pose[2] = scale.z;
}

inline void SetBoneRotation(float* pose, int bone, const COORD4& rotation)
{
    pose += bone * 12 + 4;
    pose[0] = rotation.x;
    pose[1] = rotation.y;
    pose[2] = rotation.z;
    pose[3] = rotation.w;
}

inline void GetBoneRotation(const float* pose, int bone, COORD4* rotation)
{
    pose += bone * 12 + 4;
    rotation->x = pose[0];
    rotation->y = pose[1];
    rotation->z = pose[2];
    rotation->w = pose[3];
}

inline void SetBonePosition(float* pose, int bone, const COORD3& position)
{
    pose += bone * 12 + 8;
    pose[0] = position.x;
    pose[1] = position.y;
    pose[2] = position.z;
}

inline void GetBonePosition(const float* pose, int bone, COORD3* position)
{
    pose += bone * 12 + 8;
    position->x = pose[0];
    position->y = pose[1];
    position->z = pose[2];
}

// The smaller of two numbers.
inline float Smaller(float a, float b)
{
    return a > b ? b : a;
}

// The larger of two numbers.
inline float Larger(float a, float b)
{
    return a > b ? a : b;
}

// Registers the record under the hash of its class name.
cTunables::cTunables(const char* name)
{
    RegisterTuningType(this, name);
}

// Registers the record with a precomputed class ID.
cTunables::cTunables(unsigned int typeId)
{
    RegisterTuningType(this, typeId);
}

// The base has no value storage to release.
cTunables::~cTunables()
{
}

// Exposes a Boolean value to the tuning system.
void cTunables::AddBool(const char* name, bool* value, const char* range, const char* def)
{
    AddMember(kTuningBool, 0, name, value, range, def, 0);
}

// Exposes an integer value with its range and default text.
void cTunables::AddInt(const char* name, int* value, const char* range, const char* def)
{
    AddMember(kTuningInt, 0, name, value, range, def, 0);
}

// Keeps small integer settings in their existing byte fields.
void cTunables::AddByte(const char* name, char* value, const char* range, const char* def)
{
    AddMember(kTuningByte, 0, name, value, range, def, 0);
}

// Exposes a floating-point value with its range and default text.
void cTunables::AddFloat(const char* name, float* value, const char* range, const char* def)
{
    AddMember(kTuningFloat, 0, name, value, range, def, 0);
}

// Adds a line of explanatory text without binding a value.
void cTunables::AddLabel(const char* name, const char* text)
{
    AddMember(kTuningLabel, 0, name, 0, 0, text, 0);
}

// Registers text and, when provided, the destination buffer's limit.
void cTunables::AddString(const char* name, char* value, int maxLength, const char* text)
{
    AddMember(kTuningString, 0, name, value, text, 0, maxLength);
}

// A named reference accepts records from the supplied types.
void cTunables::AddHash(const char* name, unsigned int* value, const char* typeNames)
{
    AddMember(kTuningReference, 0, name, value, typeNames, 0, 0);
}

// A name stored as a hash needs no list of type choices.
void cTunables::AddHash(const char* name, unsigned int* value)
{
    AddMember(kTuningHash, 0, name, value, 0, 0, 0);
}

// The stored value is the selected name's hash.
void cTunables::AddHashEnum(const char* name, unsigned int* value, const char* choices)
{
    AddMember(kTuningHashEnum, 0, name, value, choices, 0, 0);
}

// Registers an ordinal selection using the four-argument format.
void cTunables::AddEnum(const char* name, int* value, const char* choices, const char* extra)
{
    AddMember(kTuningNamedEnum, 0, name, value, choices, extra, 0);
}

// Stores the chosen item's position in the choice list.
void cTunables::AddEnum(const char* name, int* value, const char* choices)
{
    AddMember(kTuningEnum, 0, name, value, choices, 0, 0);
}

// Preserves a three-integer setting as one entry in the tuning text.
void cTunables::AddIntTriple(const char* name, int* values)
{
    AddMember(kTuningIntTriple, 0, name, values, 0, 0, 0);
}

// Leaves text conversion to the registered value's parser.
void cTunables::AddParsable(const char* kind, const char* name, cParsable* value,
                            const char* format)
{
    AddMember(kTuningParsable, kind, name, value, format, 0, 0);
}

// Queries the record's name hook before forwarding the member registration.
void cTunables::AddMember(int type, const char* kind, const char* name, void* value,
                         const char* options, const char* def, int length)
{
    RecordTuningMember(GetName(), type, kind, name, value, options, def, length);
}

// Tags have no effect in this build.
void cTunables::SetTag(const char*)
{
}

// Starts a named group within this record's registration.
void cTunables::BeginGroup(const char* group)
{
    RecordTuningGroupStart(GetName(), group);
}

// Closes the corresponding named group.
void cTunables::EndGroup(const char* group)
{
    RecordTuningGroupEnd(GetName(), group);
}

// Exposes an RGB triplet stored as normalized floats.
void cTunables::AddColor(const char* name, COORD3* color)
{
    AddMember(kTuningColor, 0, name, color, 0, 0, 0);
}

// Reserves descriptors for the largest tuning record loaded this session.
void AllocateTuningMembers(int capacity)
{
    gTuningMembers = new ((cMemHeap*)0) cTuningMemberRegistration[capacity];
}

// Releases the reusable member descriptors at tuning shutdown.
void FreeTuningMembers()
{
    if (gTuningMembers) {
        delete[] gTuningMembers;
        gTuningMembers = 0;
    }
}

// Registers a type name once, leaving existing registration slots in place.
void RegisterTuningType(cTunables* record, const char* name)
{
    if (!gTuningTypeCount) {
        for (int i = 0; i < cTunables::kMaxTypes; ++i) {
            cTunables::sTypes[i] = 0;
            lbl_806EFC10 = 0;
        }
    }
    if (gTuningTypeCount < cTunables::kMaxTypes && LookupTuningType(HashString(name, 0)) == -1) {
        cTunables::sTypes[gTuningTypeCount] = record;
        ++gTuningTypeCount;
    }
}

// Registers a type when the caller already has its class hash.
void RegisterTuningType(cTunables* record, unsigned int typeId)
{
    if (!gTuningTypeCount) {
        for (int i = 0; i < cTunables::kMaxTypes; ++i) {
            cTunables::sTypes[i] = 0;
            lbl_806EFC10 = 0;
        }
    }
    if (gTuningTypeCount < cTunables::kMaxTypes && LookupTuningType(typeId) == -1) {
        cTunables::sTypes[gTuningTypeCount] = record;
        ++gTuningTypeCount;
    }
}

// Refreshes the descriptor workspace when the selected record type changes.
int PrepareTuningMembers(unsigned int typeId)
{
    if (lbl_806EFC14 != typeId) {
        int slot = LookupTuningType(typeId);
        if (slot == -1) {
            return 0;
        }
        lbl_806EFC14 = typeId;
        cTunables* record = cTunables::sTypes[slot];
        lbl_806EFC10 = 0;
        gRegisteringTuningMembers = 1;
        record->Register();
        gRegisteringTuningMembers = 0;
    }
    return 1;
}

// Writes a comma-separated list of the registered types that expose a selection name.
void ListSelectableTuningTypes(char* destination, int* remaining)
{
    int first = 1;
    for (int index = 0; index < gTuningTypeCount; ++index) {
        if (cTunables::sTypes[index]->IsSelectable()) {
            if (!first) {
                *destination++ = ',';
                --*remaining;
            } else {
                first = 0;
            }
            int length = strlen(cTunables::sTypes[index]->GetName());
            strncpy(destination, cTunables::sTypes[index]->GetName(), length);
            destination += length;
            *remaining -= length;
        }
    }
    *destination = '\0';
}

// Stores one registered value and terminates its bounded name.
void RecordTuningMember(const char*, int type, const char*, const char* name,
                        void* value, const char* options, const char*, int length)
{
    gTuningMembers[lbl_806EFC10].mType = type;
    strncpy(gTuningMembers[lbl_806EFC10].mName, name, sizeof(gTuningMembers[lbl_806EFC10].mName) - 1);
    gTuningMembers[lbl_806EFC10].mName[sizeof(gTuningMembers[lbl_806EFC10].mName) - 1] = '\0';
    gTuningMembers[lbl_806EFC10].mValue = value;
    gTuningMembers[lbl_806EFC10].mOptions = options;
    gTuningMembers[lbl_806EFC10].mLength = length;
    ++lbl_806EFC10;
}

// Starts a group in the registration workspace without binding a value.
void RecordTuningGroupStart(const char*, const char* group)
{
    gTuningMembers[lbl_806EFC10].mType = kTuningGroupStart;
    strcpy(gTuningMembers[lbl_806EFC10].mName, group);
    gTuningMembers[lbl_806EFC10].mValue = 0;
    gTuningMembers[lbl_806EFC10].mOptions = 0;
    gTuningMembers[lbl_806EFC10].mLength = 0;
    ++lbl_806EFC10;
}

// Marks the end of a named group in the registration workspace.
void RecordTuningGroupEnd(const char*, const char* group)
{
    gTuningMembers[lbl_806EFC10].mType = kTuningGroupEnd;
    strcpy(gTuningMembers[lbl_806EFC10].mName, group);
    gTuningMembers[lbl_806EFC10].mValue = 0;
    gTuningMembers[lbl_806EFC10].mOptions = 0;
    gTuningMembers[lbl_806EFC10].mLength = 0;
    ++lbl_806EFC10;
}

// Reuses a named record when present, or creates one from its registered type.
cTunables* FindOrCreateTuningRecord(unsigned int typeId, unsigned int nameHash,
                                   cTunablesList::Table* table)
{
    cTunables* result = 0;
    if (PrepareTuningMembers(typeId)) {
        int index = 0;
        int found = 0;
        int registered = LookupTuningType(typeId);
        if (registered != -1) {
            if (cTunables::sTypes[registered]) {
                cTunables::sTypes[registered]->ResetValues();
            }
            cTunables* current = table->Find(typeId, nameHash);
            if (current) {
                result = current;
                found = 1;
            }
        }
        while (!found && index != gTuningTypeCount) {
            cTunables* record = cTunables::sTypes[index];
            if (record && typeId == record->GetTypeId()) {
                found = 1;
                result = cTunables::sTypes[index]->Create();
            }
            ++index;
        }
    }
    return result;
}

// Resolves a registered member name within the requested type's workspace.
int FindTuningMemberIndex(unsigned int typeId, const char* name)
{
    int found = 0;
    int index = 0;
    if (PrepareTuningMembers(typeId)) {
        while (!found && index != lbl_806EFC10) {
            if (strcmp(gTuningMembers[index].mName, name) == 0) {
                found = 1;
            } else {
                ++index;
            }
        }
    }
    if (!found) {
        index = -1;
    }
    return index;
}

// Sets one member of the type's record from its text in a tuning file, read the way the member was
// registered. The value goes to the registered record; FinishTuningRecord copies it from there.
void SetTuningMember(unsigned int typeId, int index, const char* text)
{
    if (PrepareTuningMembers(typeId) && index >= 0) {
        void* value = gTuningMembers[index].mValue;
        if (value) {
            switch (gTuningMembers[index].mType) {
            case kTuningInt:
            case kTuningEnum:
                *(int*)gTuningMembers[index].mValue = atoi(text);
                break;
            case kTuningByte:
            case kTuningByteEnum:
                *(char*)gTuningMembers[index].mValue = atoi(text);
                break;
            case kTuningShort:
                *(short*)gTuningMembers[index].mValue = atoi(text);
                break;
            case kTuningBool:
                *(bool*)gTuningMembers[index].mValue = atoi(text) ? true : false;
                break;
            case kTuningFloat:
                *(float*)gTuningMembers[index].mValue = atof(text);
                break;
            case kTuningString: {
                char* string = (char*)value;
                int length = gTuningMembers[index].mLength;
                if (length) {
                    --length;
                    strncpy(string, text, length);
                    string[length] = '\0';
                } else {
                    strcpy(string, text);
                }
                break;
            }
            case kTuningHash:
            case kTuningHashEnum:
            case kTuningReference:
                *(unsigned int*)gTuningMembers[index].mValue = HashString(text, 0);
                break;
            case kTuningNamedEnum: {
                const char* choices = gTuningMembers[index].mOptions;
                int choice = 0;
                int length = strlen(text);
                for (;;) {
                    int choiceLength = GetTokenLength(choices, ',');
                    if (!choiceLength) {
                        choice = 0;
                        break;
                    }
                    if (choiceLength == length && strncmp(choices, text, choiceLength) == 0)
                        break;
                    ++choice;
                    choices += choiceLength + 1;
                }
                *(int*)gTuningMembers[index].mValue = choice;
                break;
            }
            case kTuningParsable:
                ((cParsable*)value)->Parse(text, strlen(text));
                break;
            case kTuningIntTriple: {
                int first = 0;
                int second = 0;
                int third = 0;
                sscanf(text, lbl_806057C4, &first, &second, &third);
                ((int*)gTuningMembers[index].mValue)[0] = first;
                ((int*)gTuningMembers[index].mValue)[1] = second;
                ((int*)gTuningMembers[index].mValue)[2] = third;
                break;
            }
            case kTuningColor: {
                float scale = 1.0f / 255.0f;
                int red = 0;
                int green = 0;
                int blue = 0;
                sscanf(text, lbl_806057C4, &red, &green, &blue);
                ((float*)gTuningMembers[index].mValue)[0] = red * scale;
                ((float*)gTuningMembers[index].mValue)[1] = green * scale;
                ((float*)gTuningMembers[index].mValue)[2] = blue * scale;
                break;
            }
            case kTuningBit: {
                int set = atoi(text);
                int mask = atoi(gTuningMembers[index].mOptions);
                if (set > 0)
                    *(int*)gTuningMembers[index].mValue |= mask;
                else // Clears the whole word: the mask is negated with ! and not with ~.
                    *(int*)gTuningMembers[index].mValue &= !mask;
                break;
            }
            }
        }
    }
}

// Ends the reading of a record: the registered record, which has the values now, converts them, and
// the named record becomes a copy of it. The new contents of the registered record come from a fresh
// one, so that what the two own is not shared.
void FinishTuningRecord(unsigned int typeId, unsigned int nameHash, int loaded, cTunables* record)
{
    int slot = LookupTuningType(typeId);
    if (slot != -1) {
        if (cTunables::sTypes[slot])
            cTunables::sTypes[slot]->OnLoaded(nameHash);
        if (!record)
            record = cTunablesList::Get()->Find(typeId, nameHash, 0);
        if (record && cTunables::sTypes[slot]) {
            if (!loaded)
                record->CopyOwnedDataTo(cTunables::sTypes[slot]);
            record->~cTunables();
            int size = MEM_size(record);
            MEM_copy(record, cTunables::sTypes[slot], size);
            cTunables* fresh = cTunables::sTypes[slot]->Create();
            MEM_copy(cTunables::sTypes[slot], fresh, size);
            MEM_free(fresh);
            record->Slot9();
        }
    }
}

// Clears registered pointers while preserving the number of assigned slots.
void ClearTuningRegistrationSlots()
{
    for (int index = 0; index < gTuningTypeCount; ++index)
        cTunables::sTypes[index] = 0;
}

// Finds the registration slot by asking each occupied record for its class ID.
int FindRegisteredTuningType(unsigned int typeId)
{
    for (int index = 0; index < gTuningTypeCount; ++index) {
        cTunables* record = cTunables::sTypes[index];
        if (record && typeId == record->GetTypeId()) {
            return index;
        }
    }
    return -1;
}

// Caches registry lookups, using the secondary slots when the first bucket is occupied.
int LookupTuningType(unsigned int typeId)
{
    static int indices[512];
    static unsigned int hashes[512];
    unsigned int bucket = (typeId + ((int)typeId >> 15)) & 0xff;
    if (gTuningTypeCacheStale) {
        gTuningTypeCacheStale = 0;
        for (int i = 0; i < 512; ++i) {
            indices[i] = -1;
        }
    }
    int index = indices[bucket];
    if (index == -1) {
        index = FindRegisteredTuningType(typeId);
        if (index == -1) {
            return -1;
        }
        indices[bucket] = index;
        hashes[bucket] = typeId;
        return index;
    }
    if (hashes[bucket] == typeId) {
        return index;
    }
    for (int i = 255; i < 512; ++i) {
        if (hashes[i] == typeId) {
            return indices[i];
        }
        if (indices[i] == -1) {
            index = FindRegisteredTuningType(typeId);
            if (index != -1) {
                hashes[i] = typeId;
                indices[i] = index;
            }
            return index;
        }
    }
    return -1;
}

// Starts with no archive or record tables open.
cTunablesList::cTunablesList()
    : mDefault(0), mFallback(0), mPrimary(0), mSecondary(0), mArchive(0)
{
}

// Table and archive cleanup is handled before destroying the list.
cTunablesList::~cTunablesList()
{
}

// Releases record tables and clears the registration list before deleting the singleton.
void cTunablesList::Shutdown()
{
    CloseArchive();
    ClearOverrides();
    delete mDefault;
    mDefault = 0;
    ClearTuningRegistrations();
    delete gTunablesList;
    gTunablesList = 0;
}

// Initializes the tuning list and its member workspace on first access.
cTunablesList* cTunablesList::Get()
{
    if (!gTunablesList) {
        gTunablesList = new ((cMemHeap*)0) cTunablesList;
        gTunablesList->OpenArchive(lbl_806057E0);
        int membersAllocated = gTuningMembers ? 1 : 0;
        if (!membersAllocated) {
            AllocateTuningMembers(gTuningMemberCapacity);
        }
    }
    return gTunablesList;
}

// Opens an archive only when the tuning file provider can find it.
void cTunablesList::OpenArchive(const char* name)
{
    mArchive = 0;
    if (gTuningArchiveAccess->FileExists(name)) {
        FILESYS_addbigsync(name, 0, 0, &mArchive);
    }
}

// Closes the backing archive when the list holds a handle.
void cTunablesList::CloseArchive()
{
    if (mArchive)
        FILESYS_delbigsync(mArchive, 100);
}

// Loads the base file first and reads the companion table only after it succeeds.
int cTunablesList::LoadDefaultTables()
{
    int status = LoadTable(lbl_806057F8, mDefault, gDefaultTableCapacity);
    if (status) {
        status = LoadTable(lbl_80605808, mDefault, gCompanionTableCapacity);
    }
    return status;
}

// Loads the fallback table once, using its separate allocation heap.
int cTunablesList::LoadFallback()
{
    int status = 0;
    if (!mFallback) {
        cMemHeap* previousHeap = cMemHeap::sMain;
        cMemHeap::sMain = gMenuHeap;
        status = LoadTable(lbl_80605814, mFallback, gFallbackTableCapacity);
        cMemHeap::sMain = previousHeap;
    }
    return status;
}

// Loads records into the first override table, using its own capacity.
int cTunablesList::LoadPrimary(const char* name)
{
    return LoadTable(name, mPrimary, gPrimaryTableCapacity);
}

// Loads records into the second override table, using its own capacity.
int cTunablesList::LoadSecondary(const char* name)
{
    return LoadTable(name, mSecondary, gSecondaryTableCapacity);
}

// Loads the text of a named tuning table and allocates its index on demand.
int cTunablesList::LoadTable(const char* name, Table*& table, int capacity)
{
    char path[128] = "";
    if (!mArchive) {
        strcpy(path, "datafile/");
    }
    strcat(path, name);
    int size;
    char* source = gTuningArchiveAccess->ReadFile(path, 0x100, &size);
    if (source) {
        char* text = source;
        int length = size;
        if (mArchive) {
            length = unpacksize(source);
            text = new ((cMemHeap*)0x100) char[length + 0x400];
            text[unpack(source, text)] = '\0';
        }
        if (!table) {
            ReplaceTable(table, capacity);
        }
        if (table) {
            table->Parse(text, length);
        }
        if (mArchive) {
            delete[] text;
        }
        MEM_free(source);
    }
    return 1;
}

// Replaces a table with an empty index and fresh space for its name records.
void cTunablesList::ReplaceTable(Table*& table, int capacity)
{
    if (table) {
        delete table;
        table = 0;
    }
    table = new ((cMemHeap*)0) Table(capacity, gTuningMemberCapacity);
}

// Removes the fallback table if one was opened.
void cTunablesList::ClearFallback()
{
    if (mFallback) {
        delete mFallback;
        mFallback = 0;
    }
}

// Releases the first table in the lookup order.
void cTunablesList::ClearPrimary()
{
    delete mPrimary;
    mPrimary = 0;
}

// Releases the second table in the lookup order.
void cTunablesList::ClearSecondary()
{
    delete mSecondary;
    mSecondary = 0;
}

// Discards the second override and prepares a fresh table at the same capacity.
void cTunablesList::ResetSecondary()
{
    if (mSecondary)
        delete mSecondary;
    mSecondary = 0;
    ReplaceTable(mSecondary, gSecondaryTableCapacity);
}

// Clears the three tables that can override the default records.
void cTunablesList::ClearOverrides()
{
    ClearFallback();
    ClearPrimary();
    ClearSecondary();
}

// Searches tables in priority order using the class name and a prehashed record name.
cTunables* cTunablesList::Find(const char* typeName, unsigned int nameHash)
{
    cTunables* result = 0;
    if (mPrimary)
        result = mPrimary->Find(typeName, nameHash);
    if (!result && mSecondary)
        result = mSecondary->Find(typeName, nameHash);
    if (!result && mFallback)
        result = mFallback->Find(typeName, nameHash);
    if (!result && mDefault)
        result = mDefault->Find(typeName, nameHash);
    return result;
}

// Looks up a record by both hashes, optionally omitting the default table.
cTunables* cTunablesList::Find(unsigned int typeId, unsigned int nameHash, int omitDefault)
{
    cTunables* result = 0;
    if (mPrimary)
        result = mPrimary->Find(typeId, nameHash);
    if (!result && mSecondary)
        result = mSecondary->Find(typeId, nameHash);
    if (!result && mFallback)
        result = mFallback->Find(typeId, nameHash);
    if (!omitDefault && !result && mDefault)
        result = mDefault->Find(typeId, nameHash);
    return result;
}

// Hashes the caller's record name before searching each available table.
cTunables* cTunablesList::Find(unsigned int typeId, const char* name)
{
    unsigned int nameHash = HashString(name, 0);
    cTunables* result = 0;
    if (mPrimary)
        result = mPrimary->Find(typeId, nameHash);
    if (!result && mSecondary)
        result = mSecondary->Find(typeId, nameHash);
    if (!result && mFallback)
        result = mFallback->Find(typeId, nameHash);
    if (!result && mDefault)
        result = mDefault->Find(typeId, nameHash);
    return result;
}

// Searches the active tables in priority order when the key or its record is missing.
int cTunablesList::FindValue(unsigned int nameHash)
{
    cTunables* value = 0;
    if (mPrimary)
        value = (cTunables*)mPrimary->FindValue(nameHash);
    if ((value == (cTunables*)-1 || !value) && mSecondary)
        value = (cTunables*)mSecondary->FindValue(nameHash);
    if ((value == (cTunables*)-1 || !value) && mFallback)
        value = (cTunables*)mFallback->FindValue(nameHash);
    if ((value == (cTunables*)-1 || !value) && mDefault)
        value = (cTunables*)mDefault->FindValue(nameHash);
    return (int)value;
}

// Creates a unique-key index for the table's tuning records.
void cTunablesList::Table::AllocateIndex(int capacity)
{
    mEntries = new ((cMemHeap*)0) cHashTable(capacity, 0, 0, lbl_80605830, 96);
}

// Prepares the hash index and allocates the per-table member-name workspace.
cTunablesList::Table::Table(int capacity, int recordCapacity)
{
    AllocateIndex(capacity);
    mNames = new ((cMemHeap*)0) NameRecord[recordCapacity];
    mNameIndices = new ((cMemHeap*)0) int[recordCapacity];
}

// Destroys the indexed records and releases the table and its name workspace.
cTunablesList::Table::~Table()
{
    int count = mEntries->GetCount();
    for (int index = 0; index < count; ++index)
        delete (cTunables*)mEntries->GetFirstValueAt(index);
    delete mEntries;
    mEntries = 0;
    if (mNames)
        delete[] mNames;
    if (mNameIndices)
        delete[] mNameIndices;
    mNames = 0;
    mNameIndices = 0;
}

// Clears the current tuning records from the registration index.
void ClearTuningRegistrations()
{
    ClearTuningRegistrationSlots();
}

// Looks up a named record after verifying that the requested class is registered.
cTunables* cTunablesList::Table::Find(unsigned int typeId, unsigned int nameHash)
{
    const unsigned int typeCapacity = cTunables::kMaxTypes;
    if ((unsigned int)LookupTuningType(typeId) < typeCapacity) {
        int first, second;
        if (mEntries->FindValues(first, second, nameHash))
            return (cTunables*)first;
    }
    return 0;
}

// Uses the registered class hash for a lookup requested by class name.
cTunables* cTunablesList::Table::Find(const char* typeName, unsigned int nameHash)
{
    return Find(HashString(typeName, 0), nameHash);
}

// Returns the first stored word for a name hash.
int cTunablesList::Table::FindValue(unsigned int nameHash)
{
    return mEntries->GetFirstValue(nameHash);
}

// Reads a tuning file into the table. The file lists its records type by type: the type and its
// member names, then each record's name and the text of its members.
void cTunablesList::Table::Parse(const char* text, int length)
{
    enum { kValueCapacity = 30000 };
    if (text && length) {
        char* value = new ((cMemHeap*)0x100) char[kValueCapacity];
        const char* cursor = text;
        int copied = 0;
        while (text[length - 1] == '\n' || text[length - 1] == '\r')
            --length;
        int remaining = length;
        int mostMembers = 0;
        while ((unsigned int)(cursor - text) < (unsigned int)length) {
            const char* token;
            int tokenLength;
            SplitToken(&cursor, &remaining, ' ', &token, &tokenLength);
            unsigned int typeId = ReadHexNumber(token, 0);
            SplitToken(&cursor, &remaining, ' ', &token, &tokenLength);
            int memberCount = atoi(token);
            if (memberCount > mostMembers)
                mostMembers = memberCount;
            SplitToken(&cursor, &remaining, ';', &token, &tokenLength);
            int recordCount = atoi(token);
            for (int i = 0; i < memberCount; ++i) {
                SplitToken(&cursor, &remaining, ' ', &token, &tokenLength);
                int index = atoi(token);
                CopyToken(cursor, length, mNames[index].mName, 50, ';', &copied);
                cursor += copied + 1;
                mNameIndices[i] = index;
            }
            ++gParsedTypeCount;
            for (int i = 0; i < recordCount; ++i) {
                bool known = true;
                SplitToken(&cursor, &remaining, ' ', &token, &tokenLength);
                unsigned int nameHash = ReadHexNumber(token, 0);
                cTunables* record = FindOrCreateTuningRecord(typeId, nameHash, this);
                if (!record)
                    known = false;
                if (known && i == 0) {
                    for (int j = 0; j < memberCount; ++j) {
                        int index = mNameIndices[j];
                        mNames[index].mMemberIndex =
                            FindTuningMemberIndex(typeId, mNames[index].mName);
                    }
                }
                if (known) {
                    if (Find(typeId, nameHash))
                        mEntries->ReplaceValues((int)record, typeId, nameHash);
                    else
                        mEntries->AppendUnsorted((int)record, typeId, nameHash);
                }
                lbl_806EFC18 = cursor;
                SplitToken(&cursor, &remaining, ';', &token, &tokenLength);
                int valueCount = atoi(token);
                for (int j = 0; j < valueCount; ++j) {
                    SplitToken(&cursor, &remaining, ' ', &token, &tokenLength);
                    int index = atoi(token);
                    CopyToken(cursor, length, value, kValueCapacity, ';', &copied);
                    cursor += copied + 1;
                    if (known)
                        SetTuningMember(typeId, mNames[index].mMemberIndex, value);
                }
                if (known)
                    FinishTuningRecord(typeId, nameHash, 1, record);
            }
        }
        mEntries->SortEntries();
        delete value; // Not delete[], though it is an array.
    }
}

// The base record supplies no action for this hook.
void cTunables::ResetValues()
{
}

// The base record supplies no action for this hook.
void cTunables::CopyOwnedDataTo(cTunables*)
{
}

// A record without derived state needs no reset here.
void cTunables::OnLoaded(unsigned int nameHash)
{
}

// The base record supplies no action for this hook.
void cTunables::Slot9()
{
}

// The base record supplies no value for this hook.
int cTunables::IsSelectable()
{
    return 0;
}

// The angles are kept in radians, but the matrix is made from degrees.
void cSceneObject::BuildTransform()
{
    float degrees = 57.295776f;
    const COORD3& position = GetPosition();
    if (mUseQuat) {
        mTransform.BuildSQT(mScale.x, mScale.y, mScale.z, mQuat.x, mQuat.y, mQuat.z, mQuat.w,
                            position.x, position.y, position.z);
    } else {
        const COORD3& angles = mAngles;
        mTransform.BuildSRT(mScale.x, mScale.y, mScale.z, angles.x * degrees, angles.y * degrees,
                            angles.z * degrees, position.x, position.y, position.z);
    }
}

// Transforms all four components through the staged point operation.
void cSceneObject::TransformLocalPoint(const COORD4* input, COORD4* output)
{
    if (!mMatrixValid)
        BuildTransform();
    COORD4 point = *input;
    COORD4 result = *output;
    mTransform.TransformPoint(point, result);
    *output = result;
}

// Applies the placement matrix's three-component point operation.
void cSceneObject::TransformLocalPoint(const COORD3* input, COORD3* output)
{
    if (!mMatrixValid)
        BuildTransform();
    mTransform.TransformPoint(*input, *output);
}

// Records a complete translation in the pose stream.
void cSceneObject::SavePosition(unsigned int** stream)
{
    COORD3* position = (COORD3*)*stream;
    *position++ = mPosition;
    *stream = (unsigned int*)position;
}

// Places the object between two recorded positions.
void cSceneObject::BlendPosition(const unsigned int** from, const unsigned int** to, float t)
{
    float fraction = t;
    if (*from && *to) {
        COORD3 start = *(*(const COORD3**)from)++;
        COORD3 end = *(*(const COORD3**)to)++;
        SetPosition(Add(Scale(Subtract(end, start), fraction), start));
    }
}

// Records the active rotation representation without converting it.
void cSceneObject::SaveRotation(unsigned int** stream)
{
    if (mUseQuat) {
        const cQuat& quat = mQuat;
        *(float*)(*stream)++ = quat.x;
        *(float*)(*stream)++ = quat.y;
        *(float*)(*stream)++ = quat.z;
        *(float*)(*stream)++ = quat.w;
    } else {
        COORD3* angles = (COORD3*)*stream;
        *angles++ = mAngles;
        *stream = (unsigned int*)angles;
    }
}

// Turns the object to between two recorded rotations. Two quaternions are mixed as quaternions and
// two sets of angles an angle at a time; when only one is a quaternion, the object takes it as it
// is.
void cSceneObject::BlendRotation(const unsigned int** from, const unsigned int** to, float t,
                                 int fromQuat, int toQuat)
{
    COORD3 fromAngles;
    COORD3 toAngles;
    if (*from && *to) {
        if (fromQuat && toQuat) {
            cQuat start((*(const float**)from)[0], (*(const float**)from)[1],
                        (*(const float**)from)[2], (*(const float**)from)[3]);
            *from += 4;
            cQuat end((*(const float**)to)[0], (*(const float**)to)[1],
                      (*(const float**)to)[2], (*(const float**)to)[3]);
            *to += 4;
            cQuat result;
            BlendTurns(*(COORD4*)&start, *(COORD4*)&end, t, (COORD4*)&result);
            SetQuat(result);
        } else if (fromQuat || toQuat) {
            if (toQuat) {
                fromAngles = *(*(const COORD3**)from)++;
                cQuat end((*(const float**)to)[0], (*(const float**)to)[1],
                          (*(const float**)to)[2], (*(const float**)to)[3]);
                *to += 4;
                SetQuat(end);
            } else {
                toAngles = *(*(const COORD3**)to)++;
                cQuat start((*(const float**)from)[0], (*(const float**)from)[1],
                            (*(const float**)from)[2], (*(const float**)from)[3]);
                *from += 4;
                SetQuat(start);
            }
        } else {
            fromAngles = *(*(const COORD3**)from)++;
            toAngles = *(*(const COORD3**)to)++;
            COORD3 result = gZeroCoord3;
            result.x = fromAngles.x + AngleBetween(toAngles.x, fromAngles.x) * t;
            result.y = fromAngles.y + AngleBetween(toAngles.y, fromAngles.y) * t;
            result.z = fromAngles.z + AngleBetween(toAngles.z, fromAngles.z) * t;
            SetAngles(result);
        }
    }
}

// Sets the per-record workspace capacity before loading any tables.
void ConfigureTuningMemberCapacity(int capacity)
{
    gTuningMemberCapacity = capacity;
    AllocateTuningMembers(capacity);
}

// An empty event list owns no entry array.
cAnimationEventList::cAnimationEventList()
    : mCount(0), mEntries(0)
{
}

// Releases the list's separately allocated marker records.
cAnimationEventList::~cAnimationEventList()
{
    delete[] mEntries;
}

// Reads the events: how many there are, then each one's class, name, time and duration. They are
// put in the order they happen.
void cAnimationEventList::Parse(const char* text, int size)
{
    mCount = atoi(text);
    if (mEntries) {
        delete[] mEntries;
        mEntries = 0;
    }
    if (mCount)
        mEntries = new ((cMemHeap*)((unsigned int)cMemHeap::sMain | 0x100)) cAnimationEventEntry[mCount];
    const char* cursor = text;
    int remaining = size;
    const char* token;
    int tokenLength;
    SplitToken(&cursor, &remaining, '#', &token, &tokenLength);
    int i;
    for (i = 0; i < mCount; ++i) {
        SplitToken(&cursor, &remaining, ',', &token, &tokenLength);
        mEntries[i].mEventType = HashString(token, tokenLength);
        SplitToken(&cursor, &remaining, ',', &token, &tokenLength);
        mEntries[i].mName = HashString(token, tokenLength);
        SplitToken(&cursor, &remaining, ',', &token, &tokenLength);
        mEntries[i].mTime = atof(token);
        SplitToken(&cursor, &remaining, '#', &token, &tokenLength);
        mEntries[i].mDuration = atof(token);
    }
    i = 0;
    while (i < mCount - 1) {
        if (mEntries[i].mTime > mEntries[i + 1].mTime) {
            // Not a swap: both places get the later entry, and the earlier one is lost.
            cAnimationEventEntry entry;
            entry = mEntries[i + 1];
            mEntries[i + 1] = entry;
            mEntries[i] = entry;
            if (i > 0)
                --i;
        } else {
            ++i;
        }
    }
}

// Fills in where each limb is just before its event is handled.
void cAnimationEventList::DispatchEvents(cWarpObject* target, const int* indices, int count,
                                         cNodeSource* nodes, cLibNode* listener)
{
    int boundary = gAnimationEndEvent;
    for (int i = 0; i < count; ++i) {
        if (indices[i] == kEnded) {
            listener->HandleEvent(boundary, 0, 0);
        } else if (indices[i] == kStartedOver) {
            listener->HandleEvent(boundary, 0, 1);
        } else {
            cAnimationEvent* event = GetEvent(indices[i]);
            if (event) {
                cAnimationTransformEvent* placed = event->GetTransformEvent();
                if (nodes && placed) {
                    COORD3 position;
                    if (placed->UseLimbTransform()) {
                        cQuat orientation;
                        nodes->GetNode(placed->GetTransformLimb(), &position, 0,
                                       (COORD4*)&orientation);
                        placed->SetOrientation(orientation);
                        placed->SetPosition(position);
                    } else {
                        nodes->GetNode(placed->GetTransformLimb(), &position, 0, 0);
                        placed->SetPosition(position);
                    }
                }
                event->Dispatch(target, listener, mEntries[indices[i]].mTime,
                                mEntries[indices[i]].mDuration);
            }
        }
    }
}

// Returns the tuning record for the event stored at this index.
cAnimationEvent* cAnimationEventList::GetEvent(int index)
{
    cTunablesList* list = cTunablesList::Get();
    return (cAnimationEvent*)list->Find(mEntries[index].mEventType, mEntries[index].mName, 0);
}

// Finds the first event of a requested type.
int cAnimationEventList::FindEventType(unsigned int type)
{
    for (int index = 0; index < mCount; ++index) {
        if (mEntries[index].mEventType == type) {
            return index;
        }
    }
    return -1;
}

// Sends the event's code and record to the playback target and optional listener.
void cAnimationEvent::Dispatch(cWarpObject* target, cLibNode* listener, float, float)
{
    RaiseEvent(target, GetEventType(), this, 1, listener);
}

// Works out where a node of the skeleton will be when the current animation has played for a time
// (in seconds, at this many frames a second). With an event the time counts from the event's
// start and stops at its end. Returns 0 if the animation has no such event.
int cAnimationNode::GetNodeAtTime(int node, unsigned int event, COORD3* position, MATRIX3* rotation,
                                  float time, float rate)
{
    cWarpPlayback playbacks[cPlaybackList::kCapacity];
    Slot* slot = &mSlots[mSlot];
    cChoice choice = slot->mChoice;
    if (slot->mChooser->UpdateChoice(&choice, mContext))
        slot->mChoice = choice;
    int count = slot->mChoice.mAssetCount;
    if (count) {
        float fraction = 0.0f;
        for (int i = 0; i < count; ++i) {
            cAnimation* animation = slot->mChoice.mAssets[i]->GetAsset()->GetAnimation();
            cWarpPlayback* playback = &playbacks[i];
            playback->mAbsTrans = slot->mAbsTrans;
            playback->mStarted = slot->mStarted;
            playback->mMoveWeight = 0.0f;
            playback->mPathHeading = slot->mPathHeading;
            playback->mHeading = mHeading;
            playback->mAnimName = animation->GetAnimName();
            playback->mInfo = animation->GetAnimInfo();
            if (i == 0) {
                float lastFrame = (float)animation->GetFrameCount() - 1.0f;
                if (event) {
                    cAnimationEventList& events = playback->mInfo->GetEvents();
                    int index = events.FindEventType(event);
                    if (index == -1)
                        return 0;
                    float start = events.GetEventTime(index) / rate;
                    float end = start + events.GetEventDuration(index) / rate;
                    float played = time * playback->mInfo->GetDataRate();
                    float reached = start + played;
                    if (reached > end)
                        reached = end;
                    if (reached < start)
                        reached = start;
                    fraction = reached * rate / lastFrame;
                } else {
                    fraction = slot->mTime +
                               time * playback->mInfo->GetDataRate() * rate / lastFrame;
                }
            }
            playback->mFraction = fraction > 1.0f ? 1.0f : fraction < 0.0f ? 0.0f : fraction;
            playback->mLastFraction = slot->mTime;
            playback->mWeight = slot->mChoice.mWeights[i];
        }
    }
    // The warps are gone through here and after the pose, but nothing is done with them.
    for (int i = 0; i < Slot::kWarpCount; ++i) {
    }
    if (!lbl_806242A0)
        mPose->Pose(playbacks, count, cWarpObject::kWithHands | cWarpObject::kInPlace,
                    cWarpObject::kBody);
    else
        mPose->Pose(playbacks, count, cWarpObject::kWithHands, cWarpObject::kBody);
    for (int i = 0; i < Slot::kWarpCount; ++i) {
    }
    return ((cPoseNode*)mContext->GetAuxiliaryAnimationNode())
        ->GetNode(node, position, rotation, 0);
}

// Restores the standard rate, with looping and mirroring disabled.
void cAnimPlaybackSettings::Reset()
{
    mLoop = 0;
    mDataRate = lbl_806059CC;
    mMirror = false;
}

// Keeps the active playback settings when no override record is present.
void cAnimPlaybackSettings::CopyFrom(const cAnimPlaybackSettings* other)
{
    if (other) {
        *this = *other;
    }
}

// The first animation's settings count for the whole pose.
void cAnimPlaybackSettings::Combine(const cAnimPlaybackSettings*)
{
}

// Registers the record and starts with no event markers.
cAnimInfo::cAnimInfo()
    : cTunables(lbl_8069593C)
{
}

// Exposes the playback options and the available types for event registration.
void cAnimInfo::Register()
{
    AddByte(lbl_806059D0, &mPlayback.mLoop, lbl_806059D8, 0);
    AddBool(lbl_806059E0, &mPlayback.mMirror, lbl_806059E8, lbl_806059EC);
    AddFloat(lbl_806059F0, &mPlayback.mDataRate, lbl_806059FC, 0);
    char tags[2000];
    int remaining = sizeof(tags);
    ListSelectableTuningTypes(tags, &remaining);
    AddParsable(lbl_80605A04, lbl_80605A0C, &mEvents, tags);
}

// The event list releases its markers before the tuning record goes away.
cAnimInfo::~cAnimInfo()
{
}

// The tuning system uses the main heap for a new playback settings record.
cTunables* cAnimInfo::Create()
{
    return new (cMemHeap::sMain) cAnimInfo;
}

// Finds the playback settings for a named animation.
cAnimInfo* cAnimInfo::Find(unsigned int nameHash)
{
    return (cAnimInfo*)cTunablesList::Get()->Find(lbl_8069593C, nameHash, 0);
}

// Resets playback values without disturbing the event list.
void cAnimInfo::ResetValues()
{
    mPlayback.Reset();
}

// Starts empty, for the body of one player.
cAnimationNode::cAnimationNode(cWarpObject* pose, int bodyPart, cTPScene* scene,
                               cChooseContext* context)
    : mPose(pose), mBodyPart(bodyPart), mScene(scene), mContext(context)
{
    mActive = 0;
    mPosing = 0;
    Reset();
}

// Stops playing and forgets the state.
void cAnimationNode::Reset()
{
    mState = 0;
    mKindId = 0;
    mUnk83C = 0;
    mLockedState = 0;
    mStateConnection = 0;
    mConnection = 0;
    mTransitionDue = 0;
    mTransition = 0;
    SetActive(0);
    mSlot = 0;
    mEventIndex = -1;
    mBlend.Clear();
    mBlend.mElapsed = 0.0f;
    mPlaybackIndex = -1;
    ClearSlots();
    mHeading = 0.0f;
    mSlotAge = -1;
    mPlaybacks.mCount = 0;
    mSavedPlaybacks.mCount = 0;
    mUnk85C = 0;
}

// The pose goes back to the bare skeleton when the node starts to play, and lets go of its
// animations when it stops.
void cAnimationNode::SetActive(int active)
{
    if (active && !mActive) {
        if (!mBodyPart)
            mPose->ResetPose();
    } else if (!mBodyPart && !active) {
        mPose->Begin(0);
        mPose->Finish(0);
    }
    mActive = active;
}

// Clears the pose's second set of animations when the posing stops.
void cAnimationNode::SetPosing(int posing)
{
    if (posing && !mPosing && !mBodyPart) {
        // Nothing is left here: the start of the posing needs no work.
    } else if (!mBodyPart && !posing && mPosing) {
        mPose->Begin(cWarpObject::kAlternateBank);
        mPose->Finish(cWarpObject::kAlternateBank);
    }
    mPosing = posing;
}

// Lets go of every animation the pose uses, in both of its sets.
void cAnimationNode::ReleaseAnimations()
{
    mPose->Begin(0);
    mPose->Finish(0);
    gReleasingAlternateBank = 1;
    mPose->Begin(cWarpObject::kAlternateBank);
    mPose->Finish(cWarpObject::kAlternateBank);
    gReleasingAlternateBank = 0;
}

// An empty slot plays nothing, so it does not bend anything either.
void cAnimationNode::Slot::SetInUse(int inUse)
{
    mInUse = inUse;
    if (!inUse) {
        mChoice.mFit.mHasOffset = 0;
        mChoice.mFit.mHasRate = 0;
        mChoice.mFit.mHasTurn = 0;
    }
}

// The two shares make 1. When the blend is over, the slot blended from is free again. Before the
// blend starts, the share it starts from is stored, but the interpolated one replaces it at once.
void cAnimationNode::UpdateBlend(float* weights)
{
    float weight;
    float fraction;
    if (mBlend.mDuration != 0.0f)
        fraction = mBlend.mElapsed / mBlend.mDuration;
    else
        fraction = 1.0f;
    if (fraction <= 0.0f)
        weight = mBlend.mFrom;
    if (fraction >= 1.0f)
        weight = mBlend.mTo;
    else
        weight = gCurveInterpolator->Interpolate(mBlend.mFrom, mBlend.mTo, mBlend.mFromSlope,
                                           mBlend.mToSlope, fraction);
    weights[1] = weight;
    weights[0] = 1.0f - weight;
    if (weights[0] == 0.0f || fraction == 1.0f)
        mSlots[(mSlot + 2) % 3].SetInUse(0);
}

// The player's debug page shows these: weight, name, time and frame rate.
int cAnimationNode::ListPlaybacks(char** lines, int capacity)
{
    int i;
    for (i = 0; i < mSavedPlaybacks.mCount && i < capacity; ++i) {
        bool flip = mSavedPlaybacks.mEntries[i].mInfo->IsMirrored() || mContext->IsFlipped();
        sprintf(lines[i], "%d%%%%%s - %x(%#5.1f) r:%.1f",
                (int)(mSavedPlaybacks.mEntries[i].mWeight * 100.0f), flip ? "(flip)" : "",
                mSavedPlaybacks.mEntries[i].mAnimName,
                mSavedPlaybacks.mEntries[i].mFraction * 100.0f,
                mSavedPlaybacks.mEntries[i].mInfo->GetDataRate());
    }
    return i;
}

// Plays the next frame: picks what each of the two newest slots plays, moves the animations on,
// makes the pose from them and tells the player about the events they reached. The warps then
// change the speed or the finished pose. flags has 2 set when the whole pose is needed at once.
void cAnimationNode::Update(int flags)
{
    int transitioned = 0;
    int hasWarps = 0;
    if (!mBodyPart)
        mPose->Begin(flags);
    if (!mActive) {
        if (mBodyPart || !mKindId)
            return;
        SetActive(1);
    }

    mBlend.mElapsed += gFrameStep * (1.0f / 60.0f);
    if (mTransitionDue) {
        cTransition* transition = mTransition;
        mTransition = 0;
        mTransitionDue = 0;
        transitioned = 1;
        StartTransition(transition);
    }

    mPlaybacks.mCount = 0;
    int found[kFoundCapacity];
    int foundCount = 0;
    cAnimInfo* info = 0;
    float weights[2];
    int playbackIndices[2];
    UpdateBlend(weights);

    int first = (mSlot + 2) % 3;
    int slot;
    int i;
    int j;
    for (i = 0, slot = first; i < 2; ++i, slot = (slot + 1) % 3) {
        SetSlotAge(slot);
        playbackIndices[i] = -1;
        if (mSlots[slot].GetInUse()) {
            cChoice choice;
            int changed;
            if (transitioned && slot == mSlot)
                changed = mSlots[slot].mChooser->ChooseAgain(&choice, mContext);
            else
                changed = mSlots[slot].mChooser->UpdateChoice(&choice, mContext);
            if (changed)
                mSlots[slot].mChoice = choice;
            int assetCount = mSlots[slot].mChoice.mAssetCount;
            if (!mBodyPart) {
                j = 0;
                cAnimationWarp* warp;
                do {
                    warp = mSlots[slot].mWarps[j];
                    if (warp && mSlots[slot].mChoice.mAssetCount > 0)
                        warp->Begin(&mSlots[slot].mChoice, mContext);
                    ++j;
                } while (warp && j < Slot::kWarpCount);
                hasWarps = hasWarps || j > 1;
            }
            for (j = 0; j < assetCount; ++j) {
                cAnimAsset* asset = mSlots[slot].mChoice.mAssets[j]->GetAsset();
                cWarpPlayback* playback = &mPlaybacks.mEntries[mPlaybacks.mCount];
                playback->mAbsTrans = mSlots[slot].mAbsTrans;
                playback->mStarted = mSlots[slot].mStarted;
                playback->mPathHeading = mSlots[slot].mPathHeading;
                playback->mFit = mSlots[slot].mChoice.mFit;
                playback->mHeading = mHeading;
                playback->mFraction = mSlots[slot].mTime;
                playback->mFrameTime = gFrameStep * (1.0f / 60.0f);
                playback->mWeight = mSlots[slot].mChoice.mWeights[j] * weights[i];
                if (playback->mFit.mHasRate && playback->mFraction >= playback->mFit.mRateStart &&
                    playback->mFraction < playback->mFit.mRateEnd)
                    playback->mFrameTime *= playback->mFit.mRate;
                int added = asset->Describe(playback, cPlaybackList::kCapacity - mPlaybacks.mCount);
                if (j == 0)
                    playbackIndices[i] = mPlaybacks.mCount;
                if (slot == mSlot) {
                    if (j == 0) {
                        mPlaybackIndex = mPlaybacks.mCount;
                        if (mLockedState == mKindId)
                            mLockedState = 0;
                        info = playback->mInfo;
                    }
                    playback->mMoveWeight = mSlots[slot].mChoice.mWeights[j];
                } else {
                    playback->mMoveWeight = 0.0f;
                }
                mPlaybacks.mCount += added;
            }
        }
    }
    SetSlotAge(-1);

    mPose->Advance(mPlaybacks.mEntries, mPlaybacks.mCount, flags);

    if (hasWarps && !mBodyPart) {
        for (i = 0, slot = first; i < 2; ++i, slot = (slot + 1) % 3) {
            SetSlotAge(slot);
            if (playbackIndices[i] != -1) {
                j = 0;
                cAnimationWarp* warp;
                do {
                    warp = mSlots[slot].mWarps[j];
                    if (warp) {
                        int index = playbackIndices[i];
                        if (mSlots[slot].mChoice.mAssetCount > 0)
                            warp->AdjustTime(&mPlaybacks.mEntries[index], &mSlots[slot].mChoice,
                                             mContext);
                    }
                    ++j;
                } while (warp && j < Slot::kWarpCount);
            }
        }
        SetSlotAge(-1);
    }

    int needsPlace = UpdateEvents(mPlaybacks.mEntries, mPlaybacks.mCount, &mEventIndex, found,
                                  kFoundCapacity, &foundCount);
    if (!mBodyPart) {
        bool showPose = needsPlace || (flags & cWarpObject::kWithHands);
        int poseFlags = cWarpObject::kMoving;
        if (showPose) {
            poseFlags |= cWarpObject::kWithHands;
            mUnk85C = 1;
        }
        mPose->Pose(mPlaybacks.mEntries, mPlaybacks.mCount, poseFlags, cWarpObject::kBody);
    }
    if (foundCount && info)
        info->GetEvents().DispatchEvents(mPose, found, foundCount, mPose, this);

    if (hasWarps && !mBodyPart) {
        for (i = 0, slot = first; i < 2; ++i, slot = (slot + 1) % 3) {
            SetSlotAge(slot);
            if (playbackIndices[i] != -1) {
                j = 0;
                cAnimationWarp* warp;
                do {
                    warp = mSlots[slot].mWarps[j];
                    if (warp) {
                        int index = playbackIndices[i];
                        if (mSlots[slot].mChoice.mAssetCount > 0)
                            warp->Apply(&mPlaybacks.mEntries[index], &mSlots[slot].mChoice,
                                        mContext, mPose);
                    }
                    ++j;
                } while (warp && j < Slot::kWarpCount);
            }
        }
        SetSlotAge(-1);
    }

    for (i = 0, slot = first; i < 2; ++i, slot = (slot + 1) % 3) {
        if (playbackIndices[i] != -1) {
            mSlots[slot].mTime = mPlaybacks.mEntries[playbackIndices[i]].mFraction;
            mSlots[slot].mStarted = mPlaybacks.mEntries[playbackIndices[i]].mStarted;
            mSlots[slot].mPathHeading = mPlaybacks.mEntries[playbackIndices[i]].mPathHeading;
            mHeading = mPlaybacks.mEntries[playbackIndices[i]].mHeading;
        }
    }
    if (transitioned && mUnk83C && mUnk83C != mKindId)
        GoToState(0);
}

// The pose lets go of the animations that were not used.
void cAnimationNode::FinishPose(int flags)
{
    mPose->Finish(flags);
}

// Shows what LoadPlaybacks read back. A second body only does so while the context asks for it.
void cAnimationNode::ShowSavedPose()
{
    if (!mBodyPart)
        mPose->Begin(cWarpObject::kAlternateBank);
    if (!mBodyPart || !mContext->GetBestDetailLevel() ||
        (mContext->IsUnk71CPositive() && mBodyPart == cWarpObject::kFace))
        mPose->Pose(mSavedPlaybacks.mEntries, mSavedPlaybacks.mCount,
                    cWarpObject::kAlternateBank | cWarpObject::kWithHands, mBodyPart);
}

// Words and half words of a stream that a caller keeps the position in.
inline void WriteWord(unsigned int** stream, unsigned int value)
{
    *(*stream)++ = value;
}

inline void WriteHalf(unsigned int** stream, unsigned short value)
{
    *(*(unsigned short**)stream)++ = value;
}

// Fractions and weights take 16 bits each. The pointer's lowest bit holds mAbsTrans.
void cAnimationNode::SavePlaybacks(unsigned int** stream)
{
    unsigned int* out = *stream;
    unsigned int** cursor = &out;
    const float angleScale = 10430.06f;
    int count = mPlaybacks.mCount;
    if (count > cPlaybackList::kCapacity)
        count = cPlaybackList::kCapacity;
    const cWarpPlayback* playback = mPlaybacks.mEntries;
    for (int i = 0; i < count; ++i, ++playback) {
        float fraction = playback->mFraction;
        unsigned int info = (unsigned int)playback->mInfo;
        info |= playback->mAbsTrans;
        if (fraction < 0.0f)
            fraction = 0.0f;
        else if (fraction > 1.0f)
            fraction = 1.0f;
        float weight = playback->mWeight;
        if (weight < 0.0f)
            weight = 0.0f;
        else if (weight > 1.0f)
            weight = 1.0f;
        int angles = 0;
        if (!mBodyPart) {
            short heading = (short)(AngleBetween(playback->mHeading, 0.0f) * angleScale);
            short turned = (short)(AngleBetween(playback->mPathHeading, 0.0f) * angleScale);
            angles = (unsigned short)heading | (turned << 16);
        }
        WriteWord(cursor, playback->mAnimName);
        WriteWord(cursor, info);
        WriteHalf(cursor, (int)(fraction * 65535.0f));
        WriteHalf(cursor, (int)(weight * 65535.0f));
        if (!mBodyPart)
            WriteWord(cursor, angles);
    }
    *stream = out;
}

// Reads what SavePlaybacks wrote. The list tells how many there are.
void cAnimationNode::LoadPlaybacks(const unsigned int** stream, cPlaybackList* list)
{
    int count = list->mCount;
    if (count > cPlaybackList::kCapacity)
        count = cPlaybackList::kCapacity;
    const float fractionScale = 1.0f / 65535.0f;
    const float angleScale = 1.0f / 10430.06f;
    cWarpPlayback* playback = list->mEntries;
    for (int i = 0; i < count; ++i, ++playback) {
        unsigned int animName = *(*stream)++;
        unsigned int info = *(*stream)++;
        unsigned int packed = *(*(const unsigned short**)stream)++;
        float fraction = packed * fractionScale;
        if (fraction < 0.0f)
            fraction = 0.0f;
        else if (fraction > 1.0f)
            fraction = 1.0f;
        packed = *(*(const unsigned short**)stream)++;
        float weight = packed * fractionScale;
        if (weight < 0.0f)
            weight = 0.0f;
        else if (weight > 1.0f)
            weight = 1.0f;
        short heading = 0;
        short turned = 0;
        if (!mBodyPart) {
            int angles = *(*stream)++;
            heading = angles;
            turned = angles >> 16;
        }
        playback->mAnimName = animName;
        playback->mAbsTrans = info & 1;
        playback->mInfo = (cAnimInfo*)(info & ~1);
        playback->mFraction = fraction;
        playback->mWeight = weight;
        if (!mBodyPart) {
            playback->mHeading = heading * angleScale;
            playback->mPathHeading = turned * angleScale;
        }
        playback->mStarted = 1;
        playback->mLastFraction = playback->mFraction;
        playback->mMoveWeight = 0.0f;
        playback->mFrameTime = 0.0f;
    }
}

// Reads two recorded frames and makes one between them. An animation in both is played at a
// fraction between the two; one that is only in the second is added with its share. Animations
// with next to no share are left out.
void cAnimationNode::BlendPlaybacks(int fromCount, int toCount, const unsigned int** from,
                                    const unsigned int** to, float weight)
{
    const unsigned int* fromStream = *from;
    const unsigned int* toStream = *to;
    const unsigned int** fromCursor = &fromStream;
    const unsigned int** toCursor = &toStream;
    static cPlaybackList fromList;
    static cPlaybackList toList;
    fromList.mCount = fromCount;
    toList.mCount = toCount;
    LoadPlaybacks(fromCursor, &fromList);
    LoadPlaybacks(toCursor, &toList);

    cWarpPlayback* entry = mSavedPlaybacks.mEntries;
    cWarpPlayback* added = toList.mEntries;
    int count = fromCount;
    const float smallest = 0.001f;
    float toShare = weight;
    float fromShare = 1.0f - toShare;
    int used[cPlaybackList::kCapacity];
    int j;
    mSavedPlaybacks = fromList;
    if (fromCount && toCount) {
        for (j = 0; j < fromCount; ++entry, ++j) {
            entry->mWeight *= fromShare;
            used[j] = 0;
        }
        for (j = 0; j < toCount; ++j, ++added)
            added->mWeight *= toShare;
    }

    cWarpPlayback* end = &mSavedPlaybacks.mEntries[fromCount];
    added = toList.mEntries;
    for (int i = 0; i < toCount; ++i, ++added) {
        unsigned int name = added->mAnimName;
        float share = added->mWeight;
        float fraction = added->mFraction;
        float heading = added->mHeading;
        float turned = added->mPathHeading;
        int found = 0;
        entry = mSavedPlaybacks.mEntries;
        if (toCount >= fromCount) {
            for (j = 0; j < fromCount; ++entry, ++j) {
                if (!used[j] && name == entry->mAnimName) {
                    used[j] = 1;
                    found = 1;
                    break;
                }
            }
        } else {
            int candidates[cPlaybackList::kCapacity];
            int candidateCount = 0;
            for (j = 0; j < fromCount; ++entry, ++j) {
                if (!used[j] && name == entry->mAnimName)
                    candidates[candidateCount++] = j;
            }
            if (candidateCount > 0) {
                for (j = 0; j < candidateCount; ++j) {
                    cWarpPlayback* candidate = &mSavedPlaybacks.mEntries[candidates[j]];
                    if (fraction > candidate->mFraction) {
                        used[candidates[j]] = 1;
                        entry = candidate;
                        found = 1;
                        break;
                    }
                }
                if (!found) {
                    used[candidates[0]] = 1;
                    found = 1;
                    entry = &mSavedPlaybacks.mEntries[candidates[0]];
                }
            }
        }
        if (found) {
            float entryShare = entry->mWeight;
            float entryFraction = entry->mFraction;
            float entryHeading = entry->mHeading;
            float entryTurned = entry->mPathHeading;
            float bothShares = entryShare + share;
            entry->mWeight = bothShares;
            if (fraction >= entryFraction) {
                entry->mFraction = entryFraction + (fraction - entryFraction) * toShare;
            } else {
                fraction += 1.0f;
                float blended = entryFraction + (fraction - entryFraction) * toShare;
                if (blended > 1.0f)
                    blended -= 1.0f;
                entry->mFraction = blended;
            }
            entry->mHeading = entryHeading + AngleBetween(heading, entryHeading) * toShare;
            entry->mPathHeading = entryTurned + AngleBetween(turned, entryTurned) * toShare;
        } else if (share > smallest && count < cPlaybackList::kCapacity) {
            *end = *added;
            ++end;
            ++count;
        }
    }

    entry = mSavedPlaybacks.mEntries;
    cWarpPlayback* last = &entry[count - 1];
    for (j = 0; j < count; ++j, ++entry) {
        if (entry->mWeight < 0.001f) {
            --count;
            if (j < count) {
                *entry = *last;
                --last;
            }
        }
    }
    mSavedPlaybacks.mCount = count;
    *from = fromStream;
    *to = toStream;
}

// None of the three plays any longer.
void cAnimationNode::ClearSlots()
{
    for (int i = 0; i < 3; ++i)
        mSlots[i].SetInUse(0);
}

// The slot before the current one, around the ring of three.
unsigned int cAnimationNode::GetPreviousAnimationKind()
{
    unsigned int kind = 0;
    if (mSlots[(mSlot + 2) % 3].GetInUse())
        kind = mSlots[(mSlot + 2) % 3].mKindId;
    return kind;
}

// Asks the state's chooser for an animation and copies the state's settings beside it.
int cAnimationNode::LoadSlot(unsigned int state, Slot* slot, cChooseContext* context, int b, int c)
{
    SetSlotAge((mSlot + 1) % 3);
    cState* record = FindState(state);
    cChoice choice;
    slot->mChooser = (cChooser*)cTunablesList::Get()->FindValue(record->GetChooserListName());
    if (!slot->mChooser->Choose(&choice, context, b, c) || !choice.mAssetCount)
        return 0;
    slot->mKindId = state;
    slot->mTime = 0.0f;
    slot->SetInUse(0);
    slot->mChoice = choice;
    int warpCount = record->mWarpCount;
    slot->mWarpCount = warpCount;
    for (int i = 0; i < Slot::kWarpCount; ++i) {
        if (i < warpCount) {
            int warp = cTunablesList::Get()->FindValue(record->mWarpNames[i]);
            if (warp != -1)
                slot->mWarps[i] = (cAnimationWarp*)warp;
        } else {
            slot->mWarps[i] = 0;
        }
    }
    slot->mAbsTrans = record->mAbsTrans;
    slot->mStarted = 0;
    return 1;
}

// Loads the slot after the current one, for the player's own context.
int cAnimationNode::LoadNextSlot(unsigned int state)
{
    return LoadSlot(state, &mSlots[(mSlot + 1) % 3], mContext, 0, 0);
}

// Makes the slot after the current one the current one and works out where in its animation to
// start: some frames in, at one of its events, or as far as the previous animation has got.
void cAnimationNode::StartSlot(float offset, unsigned int state, int mode, unsigned int fromEvent,
                               unsigned int toEvent)
{
    if (!state)
        return;
    if (!mTransitionDue)
        mSlot = (mSlot + 1) % 3;
    mEventIndex = -1;
    Slot* slot = &mSlots[mSlot];
    cState* record = FindState(state);
    slot->SetInUse(1);
    mSlots[(mSlot + 1) % 3].SetInUse(0);
    slot->mTime = 0.0f;
    slot->mStarted = 0;
    if (fromEvent) {
        cChoice choice;
        if (slot->mChooser->ChooseForEvent(&choice, mContext, fromEvent))
            slot->mChoice = choice;
    }
    bool atEvent = toEvent && toEvent != lbl_806242B0;
    if (offset != 0.0f || atEvent || mode > cTransition::kDuringEvent) {
        if (slot->mChoice.mAssetCount > 0) {
            cAnimation* animation = slot->mChoice.mAssets[0]->GetAsset()->GetAnimation();
            if (animation) {
                float eventTime;
                float duration;
                float frames = animation->GetFrameCount();
                if (atEvent) {
                    cAnimationEventList& events = animation->GetAnimInfo()->GetEvents();
                    int index = events.FindEventType(toEvent);
                    if (index == -1)
                        offset = 0.0f;
                    else
                        offset += events.GetEventTime(index);
                    if (mode > cTransition::kDuringEvent) {
                        eventTime = events.GetEventTime(index);
                        duration = events.GetEventDuration(index);
                    }
                } else if (mode > cTransition::kDuringEvent) {
                    duration = frames;
                }
                if (mode > cTransition::kDuringEvent) {
                    float part;
                    if (fromEvent == lbl_806242B0) {
                        part = mSlots[(mSlot + 2) % 3].mTime;
                    } else {
                        cAnimation* previous = mSlots[(mSlot + 2) % 3]
                                                   .mChoice.mAssets[0]
                                                   ->GetAsset()
                                                   ->GetAnimation();
                        cAnimationEventList& events = previous->GetAnimInfo()->GetEvents();
                        int index = events.FindEventType(fromEvent);
                        float previousTime = events.GetEventTime(index);
                        float previousDuration = events.GetEventDuration(index);
                        if (previousDuration < 1.0f)
                            previousDuration = 1.0f;
                        part = (mSlots[(mSlot + 2) % 3].mTime * previous->GetFrameCount() -
                                previousTime) /
                               previousDuration;
                    }
                    if (mode == cTransition::kReverseProgress)
                        part = 1.0f - part;
                    offset += duration * part;
                }
                if (frames > 0.0f)
                    slot->mTime = offset / (frames - 1.0f);
            }
        }
    }
    mState = record;
    if (record)
        SetAnimationCode(record->mActionState);
    else
        SetAnimationCode(gDefaultActionState);
    mKindId = state;
    mPlaybackIndex = -1;
    mLockedState = 0;
    mConnection = 0;
    mStateConnection = 0;
    mTransition = 0;
}

// Keeps what StartState and GoToState change.
void cAnimationNode::Save(SavedState* saved)
{
    saved->mActive = mActive;
    saved->mStateConnection = mStateConnection;
    saved->mConnection = mConnection;
    saved->mTransition = mTransition;
    saved->mUnk83C = mUnk83C;
    saved->mTransitionDue = mTransitionDue;
    saved->mNextSlot = mSlots[(mSlot + 1) % 3];
    saved->mSlot = mSlot;
    saved->mHasOffset = mSlots[mSlot].mChoice.mFit.mHasOffset;
    saved->mHasRate = mSlots[mSlot].mChoice.mFit.mHasRate;
    saved->mHasTurn = mSlots[mSlot].mChoice.mFit.mHasTurn;
    saved->mHasOffset = mSlots[mSlot].mChoice.mFit.mHasOffset;
    saved->mHasRate = mSlots[mSlot].mChoice.mFit.mHasRate;
    saved->mHasTurn = mSlots[mSlot].mChoice.mFit.mHasTurn;
    const Slot* slot = mSlots;
    for (int i = 0; i < 3; ++i, ++slot)
        saved->mInUse[i] = slot->mInUse;
}

// Puts all of it back.
void cAnimationNode::Restore(const SavedState* saved)
{
    SetActive(saved->mActive);
    mStateConnection = saved->mStateConnection;
    mConnection = saved->mConnection;
    mTransition = saved->mTransition;
    mUnk83C = saved->mUnk83C;
    mTransitionDue = saved->mTransitionDue;
    mSlot = saved->mSlot;
    mSlots[(mSlot + 1) % 3] = saved->mNextSlot;
    mSlots[mSlot].mChoice.mFit.mHasOffset = saved->mHasOffset;
    mSlots[mSlot].mChoice.mFit.mHasRate = saved->mHasRate;
    mSlots[mSlot].mChoice.mFit.mHasTurn = saved->mHasTurn;
    for (int i = 0; i < 3; ++i)
        mSlots[i].SetInUse(saved->mInUse[i]);
}

// When the new state has nothing to play, the old one goes on.
bool cAnimationNode::StartState(unsigned int state, float frames, int lock)
{
    bool started = true;
    if (state) {
        SavedState saved;
        Save(&saved);
        if (frames == 0.0f) {
            for (int i = 0; i < 3; ++i)
                mSlots[i].SetInUse(0);
        }
        SetActive(1);
        mStateConnection = 0;
        mConnection = 0;
        mUnk83C = 0;
        if (LoadNextSlot(state)) {
            StartSlot(0.0f, state, 0, 0, 0);
            mUnk83C = state;
            mLockedState = lock ? state : 0;
            mBlend.mFrom = 0.0f;
            mBlend.mTo = 1.0f;
            mBlend.mElapsed = 0.0f;
            if (frames != 0.0f) {
                mBlend.mToSlope = 0.0f;
                mBlend.mFromSlope = 0.0f;
                mBlend.mDuration = frames * (1.0f / 60.0f);
            } else {
                mSlots[(mSlot + 2) % 3].SetInUse(0);
                mBlend.mToSlope = 0.0f;
                mBlend.mFromSlope = 0.0f;
                mBlend.mDuration = 0.0f;
            }
        } else {
            started = false;
            Restore(&saved);
        }
    } else {
        Reset();
    }
    return started;
}

// Goes through the events of an animation, its start and its end, for the first one between two
// moments (fractions of it) or after them that one of the connections has a transition for.
// Without one the first connection is taken. Returns how many frames after last it comes.
float FindTransition(cTunables** connections, int count, cAnimInfo* info, unsigned int animName,
                     float last, float fraction, cAnimationConnection** connection,
                     cTransition** transition)
{
    int i = 0;
    if (!count) {
        *connection = 0;
        *transition = 0;
        return 0.0f;
    }
    cAnimationConnection** candidates = (cAnimationConnection**)connections;
    cTransition* foundTransition = 0;
    cAnimationConnection* found = 0;
    float frames = -1.0f;
    float start = 0.0f;
    float end = 0.0f;
    float time = 0.0f;
    cAnimationEventList& events = info->GetEvents();
    int eventCount = events.GetCount();
    for (i = -1; !found && i <= eventCount; ++i) {
        unsigned int type;
        float timeEnd;
        if (frames < 0.0f) {
            frames = gAnimationProvider->QueryAnimationDuration(animName) - 1.0f;
            start = last * frames;
            end = fraction * frames;
        }
        if (i == -1) {
            type = lbl_806242B0;
            time = 0.0f;
            timeEnd = frames;
        } else if (i == eventCount) {
            type = lbl_806242B4;
            time = frames - 2.0f;
            timeEnd = time;
        } else {
            type = events.GetEventType(i);
            time = events.GetEventTime(i);
            timeEnd = time + events.GetEventDuration(i);
        }
        for (int j = 0; j < count && !found; ++j) {
            cTransition* option = candidates[j]->GetTransition(type);
            if (option) {
                if (time > end) {
                    foundTransition = option;
                    found = candidates[j];
                } else if (timeEnd >= start && option->GetBlendStart() > cTransition::kAtEvent) {
                    time = start;
                    foundTransition = option;
                    found = candidates[j];
                }
            }
        }
    }
    if (!found && count)
        found = candidates[0];
    if (connection)
        *connection = found;
    if (transition)
        *transition = foundTransition;
    time -= start;
    return time;
}

// The connection's transition for the start of an animation. Without one it is the transition of the
// last event between two moments (fractions of the animation) that has one with a blend start set.
cTransition* FindBlendTransition(cAnimationConnection* connection, cAnimInfo* info,
                                 unsigned int animName, float last, float fraction)
{
    cTransition* transition = connection->GetTransition(lbl_806242B0);
    if ((!transition || transition->GetBlendStart() <= cTransition::kAtEvent) && info) {
        float frames = -1.0f;
        float start = 0.0f;
        float end = 0.0f;
        cAnimationEventList& events = info->GetEvents();
        int i = events.GetCount();
        while (!transition && i--) {
            transition = connection->GetTransition(events.GetEventType(i));
            if (!transition || transition->GetBlendStart() > cTransition::kAtEvent) {
                if (frames < 0.0f) {
                    frames = gAnimationProvider->QueryAnimationDuration(animName);
                    start = last * frames;
                    end = fraction * frames;
                }
                float time = events.GetEventTime(i);
                if (time < end) {
                    float timeEnd = time + events.GetEventDuration(i);
                    if (timeEnd < start)
                        transition = 0;
                } else {
                    transition = 0;
                }
            } else {
                transition = 0;
            }
        }
    }
    return transition;
}

// The connection from the current animation to the one in the next slot; without one of its own,
// the state's.
void cAnimationNode::FindSlotConnection()
{
    cAnimation* current = mSlots[mSlot].mChoice.mAssets[0]->GetAsset()->GetAnimation();
    cAnimAsset* next = mSlots[(mSlot + 1) % 3].mChoice.mAssets[0]->GetAsset();
    mConnection = current->FindConnection((unsigned int)next);
    if (!mConnection)
        mConnection = mStateConnection;
}

// Loads the state a second time and lets the next frame blend to it.
void cAnimationNode::RepeatState()
{
    mStateConnection = FindStateConnection(mState, mKindId);
    if (LoadNextSlot(mKindId)) {
        FindSlotConnection();
        if (mPlaybackIndex != -1) {
            const cWarpPlayback& playback = mPlaybacks.mEntries[mPlaybackIndex];
            mTransition = FindBlendTransition(mConnection, playback.mInfo, playback.mAnimName,
                                              playback.mLastFraction, playback.mFraction);
        }
        mTransitionDue = 1;
    }
}

// Loads the state the connection leads to, or finds the connection the state's animation reaches
// first. When there is nothing to play, everything stays as it was.
int cAnimationNode::GoToState(cAnimationConnection* connection)
{
    int loaded = 1;
    SavedState saved;
    Save(&saved);
    SetActive(1);
    mConnection = 0;
    if (connection) {
        mStateConnection = connection;
    } else {
        cTunables* connections[4];
        const cWarpPlayback& playback = mPlaybacks.mEntries[mPlaybackIndex];
        int count = mState->FindConnections(mUnk83C, connections, 4);
        if (playback.mLastFraction <= playback.mFraction) {
            FindTransition(connections, count, playback.mInfo, playback.mAnimName,
                           playback.mLastFraction, playback.mFraction, &mStateConnection,
                           &mTransition);
        } else {
            if (playback.mLastFraction < 1.0f)
                FindTransition(connections, count, playback.mInfo, playback.mAnimName,
                               playback.mLastFraction, 1.0f, &mStateConnection, &mTransition);
            if (!mTransition)
                FindTransition(connections, count, playback.mInfo, playback.mAnimName,
                               0.0f, playback.mFraction, &mStateConnection, &mTransition);
        }
    }
    if (mStateConnection) {
        if (!LoadNextSlot(mStateConnection->GetDestination(mUnk83C, mContext))) {
            loaded = 0;
        } else {
            FindSlotConnection();
            if (!mTransitionDue && mConnection->HasBlendTransitions()) {
                const cWarpPlayback& playback = mPlaybacks.mEntries[mPlaybackIndex];
                mTransition = FindBlendTransition(mConnection, playback.mInfo, playback.mAnimName,
                                                  playback.mLastFraction, playback.mFraction);
                if (mTransition)
                    mTransitionDue = 1;
            }
        }
    } else {
        loaded = LoadNextSlot(mUnk83C);
        if (loaded && (mState->mSnapDefault || FindStateConnection(mState, mKindId)))
            mTransitionDue = 1;
    }
    if (!loaded)
        Restore(&saved);
    return loaded;
}

// Asks the state for one connection with that key. It counts only if it really leads there.
cAnimationConnection* cAnimationNode::FindStateConnection(cState* from, unsigned int to)
{
    if (!from)
        from = cState::Find(to);
    cAnimationConnection* connection;
    if (from->FindConnections(to, (cTunables**)&connection, 1) && connection &&
        connection->GetDestination(mUnk83C, mContext) == to)
        return connection;
    return 0;
}

// Works out how long until a connection leaves an animation that has played a fraction of its
// frames, and how far into the next animation it goes. When the transition is not known it is
// the first one that the connection has for the animation's start, its events and its end.
void GetTransitionTimes(cAnimationConnection* connection, cTransition* transition, int known,
                        cAnimInfo* info, cAnimation* next, float frames, float fraction,
                        float* wait, float* start)
{
    float duration;
    float time;
    *start = 0.0f;
    float frame = fraction * frames;
    int found = 0;
    cAnimationEventList* events;
    int count;
    if (info) {
        events = &info->GetEvents();
        count = events->GetCount();
    } else {
        count = 0;
        events = 0;
    }
    if (!known) {
        *wait = (1.0f - fraction) * frames;
        transition = connection->GetTransition(lbl_806242B0);
        duration = frames;
        time = 0.0f;
        for (int i = 0; i <= count + 1 && !found; ++i) {
            if (transition) {
                if (time >= frame) {
                    *wait = time - frame;
                    found = 1;
                } else if (transition->GetBlendStart() > cTransition::kAtEvent &&
                           frame < time + duration) {
                    *wait = 0.0f;
                    found = 1;
                }
            }
            if (!found) {
                if (i < count) {
                    transition = connection->GetTransition(events->GetEventType(i));
                    time = events->GetEventTime(i);
                    if (time > frames)
                        transition = 0;
                    duration = events->GetEventDuration(i);
                } else if (i == count) {
                    transition = connection->GetTransition(lbl_806242B4);
                    time = frames - 2.0f;
                    duration = 0.0f;
                }
            }
        }
    } else if (transition) {
        found = 1;
        if (transition->GetBlendStart() > cTransition::kDuringEvent) {
            if (transition->GetFromEvent() == lbl_806242B0) {
                duration = frames;
                time = 0.0f;
            } else if (transition->GetFromEvent() == lbl_806242B4) {
                duration = 0.0f;
                time = frames - 2.0f;
            } else {
                int index = events->FindEventType(transition->GetFromEvent());
                duration = events->GetEventDuration(index);
                time = events->GetEventTime(index);
            }
        }
    }
    if (found) {
        float nextDuration;
        int mode = transition->GetBlendStart();
        if (transition->GetToEvent() != lbl_806242B0) {
            cAnimationEventList* nextEvents = &next->GetAnimInfo()->GetEvents();
            int index = nextEvents->FindEventType(transition->GetToEvent());
            *start = nextEvents->GetEventTime(index);
            if (mode > cTransition::kDuringEvent)
                nextDuration = nextEvents->GetEventDuration(index);
        } else if (mode > cTransition::kDuringEvent) {
            nextDuration = next->GetFrameCount();
        }
        if (mode > cTransition::kDuringEvent && frame >= time) {
            float part = (frame - time) / duration;
            if (mode == cTransition::kReverseProgress)
                part = 1.0f - part;
            *start += nextDuration * part;
        }
        if (transition->GetToOffset() != 0.0f)
            *start += transition->GetToOffset();
        if (*start != 0.0f)
            *start /= next->GetFrameCount();
    }
}

// Moves a player on by a part of an animation, from one frame to another. *position, *heading and
// *placement start as the player's own and get what the hips do in that part. The first of the
// nodes is the hips; the others end up relative to it, in the world's directions and size.
void cAnimationNode::MoveAhead(cAnimation* animation, int* first, float from, float to, int count,
                               int* nodes, float* heading, COORD3* position, MATRIX4* placement,
                               COORD3* positions, float* angles)
{
    COORD3 start;
    float startAngle;
    MATRIX4 rotation;
    COORD3 offset = *positions;
    float turn = *angles;
    if (animation->GetAnimInfo()->IsMirrored()) {
        offset.x = -offset.x;
        offset.z = -offset.z;
    }
    if (*first) {
        animation->GetNodePosition(mContext, mContext->GetHipsNodeIndex(), from, &start,
                                   &startAngle, 2);
        *first = 0;
    } else {
        animation->GetNodePosition(mContext, mContext->GetHipsNodeIndex(), from, &start,
                                   &startAngle, 0);
    }
    float angle = startAngle;
    if (mContext->IsMirrored())
        angle = -angle;
    MATRIX4_multyrot(placement, -angle * (0.5f / 3.14159265f), &rotation);
    animation->GetNodePositions(mContext, count, nodes, to, positions, angles, 0);
    float scale = mContext->GetModelScaleFactor();
    for (int i = 1; i < count; ++i) {
        positions[i].x -= positions->x;
        positions[i].z -= positions->z;
        positions[i].x *= scale;
        positions[i].y *= scale;
        positions[i].z *= scale;
        if (mContext->IsMirrored())
            positions[i].x = -positions[i].x;
        MATRIX4_vect3mult3(&positions[i], &rotation, &positions[i]);
    }
    positions->x -= start.x;
    positions->z -= start.z;
    *angles -= startAngle;
    if (mContext->IsMirrored()) {
        *angles = -*angles;
        positions->x = -positions->x;
    }
    *angles += turn;
    positions->x += offset.x;
    positions->z += offset.z;
    MATRIX4_vect3mult3(positions, &rotation, positions);
    MATRIX4_multyrot(placement, *angles * (0.5f / 3.14159265f), placement);
    *heading += *angles;
    position->x += positions->x;
    position->y = positions->y;
    position->z += positions->z;
}

// A state that cannot be reached leaves the one asked for before it.
bool cAnimationNode::SetState(unsigned int state, bool lock, unsigned int connection)
{
    if (state) {
        if (!mKindId || (mPlaybackIndex == -1 && !mLockedState))
            return StartState(state, 0.0f, 0);
        unsigned int previous = mUnk83C;
        if (previous != state) {
            if (!mLockedState || mLockedState == state) {
                mUnk83C = state;
                if (!GoToState(connection ? cConnection::Find(connection) : 0)) {
                    mUnk83C = previous;
                    return false;
                }
                mLockedState = lock ? state : 0;
            } else {
                return false;
            }
        }
    } else {
        Reset();
    }
    return true;
}

// Blends as the transition says; without one, over four frames.
void cAnimationNode::StartTransition(cTransition* transition)
{
    if (mUnk83C && mState) {
        float duration = 0.0f;
        int function = 0;
        float offset;
        int start;
        unsigned int state;
        if (mStateConnection) {
            state = mStateConnection->GetDestination(mUnk83C, mContext);
            LoadNextSlot(state);
        } else {
            state = mUnk83C;
        }
        if (transition) {
            transition->GetBlend(&duration, &offset, &start, &function);
            StartSlot(offset, state, start, transition->GetFromEvent(), transition->GetToEvent());
        } else {
            StartSlot(0.0f, state, 0, 0, 0);
        }
        mBlend.mFrom = 0.0f;
        mBlend.mTo = 1.0f;
        if (transition) {
            if (function == 1) {
                mBlend.mToSlope = 1.0f;
                mBlend.mFromSlope = 1.0f;
            } else {
                mBlend.mToSlope = 0.0f;
                mBlend.mFromSlope = 0.0f;
            }
            mBlend.mDuration = duration * (1.0f / 60.0f);
            mBlend.mElapsed = 0.0f;
        } else {
            mBlend.mFromSlope = 0.0f;
            mBlend.mDuration = 4.0f / 60.0f;
            mBlend.mToSlope = 0.0f;
            mBlend.mElapsed = 0.0f;
        }
    }
}

// The end of an animation starts the next state; other events do when the connection has a
// transition for them.
void cAnimationNode::HandleEvent(int event, void* payload, int value)
{
    if (mTransitionDue)
        return;
    if (event == gAnimationEndEvent) {
        mTransition = 0;
        if (mConnection && mConnection->HasTransitionNames())
            mTransition = mConnection->GetTransition(lbl_806242B4);
        if (mTransition || (mStateConnection && !value) || mKindId != mUnk83C) {
            mTransitionDue = 1;
        } else {
            cAnimationConnection* connection = FindStateConnection(mState, mKindId);
            if (connection) {
                GoToState(connection);
                mTransitionDue = 1;
                if (mConnection && mConnection->HasTransitionNames())
                    mTransition = mConnection->GetTransition(lbl_806242B4);
                else
                    mTransition = 0;
            }
        }
    } else {
        RaiseEvent(this, event, payload, value, 0);
        if (mConnection && mConnection->HasTransitionNames()) {
            mTransition = mConnection->GetTransition(((cTunables*)payload)->GetTypeId());
            if (mTransition)
                mTransitionDue = 1;
        }
    }
    if (mTransitionDue)
        mContext->OnAnimationEvent(event, (const float*)payload, value);
}

// The animations count by their share of the player's movement.
float cAnimationNode::GetTimeToEvent(unsigned int event, int ignoreRate)
{
    float lengths[kMovingCapacity];
    float weights[kMovingCapacity];
    cAnimInfo* infos[kMovingCapacity];
    float frame = 0.0f;
    float length = 0.0f;
    int first = -1;
    for (int i = 0; i < mPlaybacks.mCount; ++i) {
        if (mPlaybacks.mEntries[i].mMoveWeight != 0.0f) {
            if (first < 0)
                first = i;
            infos[i - first] = mPlaybacks.mEntries[i].mInfo;
            weights[i - first] = mPlaybacks.mEntries[i].mMoveWeight;
            lengths[i - first] =
                gAnimationProvider->QueryAnimationDuration(mPlaybacks.mEntries[i].mAnimName) - 1.0f;
            cAnimationEventList& events = infos[i - first]->GetEvents();
            int index = events.FindEventType(event);
            if (index < 0)
                return -1.0f;
            length += lengths[i - first] * weights[i - first];
            frame += events.GetEventTime(index) * weights[i - first];
        }
    }
    float time = frame - length * mPlaybacks.mEntries[first].mFraction;
    time /= infos[0]->GetDataRate();
    if (!ignoreRate && time > 0.0f && mPlaybacks.mEntries[first].mFit.mHasRate) {
        float end = frame / length;
        float from = Larger(mPlaybacks.mEntries[first].mFit.mRateStart,
                            mPlaybacks.mEntries[first].mFraction);
        float to = Smaller(mPlaybacks.mEntries[first].mFit.mRateEnd, end);
        if (from < to - 0.0001f) {
            float part = (to - from) / (end - mPlaybacks.mEntries[first].mFraction);
            time *= part * mPlaybacks.mEntries[first].mFit.mRate;
        }
    }
    return time;
}

// Lists the events the playing animations reached this frame and starts a repeating animation over.
// Returns whether one of the events needs a place.
int cAnimationNode::UpdateEvents(cWarpPlayback* playbacks, int count, int* last, int* found,
                                 int capacity, int* foundCount)
{
    if (!count)
        return 0;

    float lengths[kMovingCapacity];
    float weights[kMovingCapacity];
    cAnimInfo* infos[kMovingCapacity];
    int first = -1;
    int i;
    for (i = 0; i < count; ++i) {
        if (playbacks[i].mMoveWeight != 0.0f) {
            if (first < 0)
                first = i;
            infos[i - first] = playbacks[i].mInfo;
            weights[i - first] = playbacks[i].mMoveWeight;
            lengths[i - first] =
                gAnimationProvider->QueryAnimationDuration(playbacks[i].mAnimName) - 1.0f;
        }
    }

    int ended = 0;
    int needsPlace = 0;
    float from = playbacks[first].mLastFraction;
    float to = playbacks[first].mFraction;
    if (infos[0]->GetPlayback()->mLoop > 0) {
        if (to >= 1.0f) {
            needsPlace = (needsPlace != 0) |
                         (FindEvents(playbacks[first].mLastFraction, 1.0f, lengths, weights, infos,
                                     count - first, last, found, capacity, foundCount, 0) != 0);
            *last = -1;
            to -= 1.0f;
            from -= 1.0f;
            found[(*foundCount)++] = cAnimationEventList::kStartedOver;
            to = ClampBetween(0.0f, to, 1.0f);
            for (i = first; i < count; ++i)
                playbacks[i].mFraction = to;
        }
    } else {
        float frame = to * lengths[0];
        float lastFrame = lengths[0] - 2.0f;
        if (to >= 1.0f || frame >= lastFrame) {
            ended = 1;
            playbacks[first].mFraction = ClampBetween(0.0f, playbacks[first].mFraction, 1.0f);
        }
    }

    needsPlace = (needsPlace != 0) |
                 (FindEvents(from, playbacks[first].mFraction, lengths, weights, infos,
                             count - first, last, found, capacity, foundCount, ended) != 0);
    if (ended)
        found[(*foundCount)++] = cAnimationEventList::kEnded;

    if (first > 0) {
        if (playbacks[0].mInfo->GetPlayback()->mLoop > 0) {
            if (playbacks[0].mFraction >= 1.0f) {
                to = playbacks[0].mFraction - 1.0f;
                to = ClampBetween(0.0f, to, 1.0f);
                for (i = 0; i < first; ++i)
                    playbacks[i].mFraction = to;
            }
        }
    }
    return needsPlace;
}

// Goes on after *last. An event counts if the average of when it comes in the animations, as a
// fraction of each, is between from and to; one at the end of the animation needs includeEnd.
int cAnimationNode::FindEvents(float from, float to, const float* lengths, const float* weights,
                               cAnimInfo** infos, int count, int* last, int* found, int,
                               int* foundCount, int includeEnd)
{
    int anyPlaced = 0;
    int done = 0;
    cAnimationEventList* lists[kMovingCapacity];
    int index;
    for (index = 0; index < count; ++index)
        lists[index] = &infos[index]->GetEvents();
    for (index = *last + 1; index < lists[0]->GetCount() && !done; ++index) {
        float fraction = 0.0f;
        float total = 0.0f;
        float time;
        for (int i = 0; i < count && !done; ++i) {
            if (index < lists[i]->GetCount()) {
                time = lists[i]->GetEventTime(index);
                if (time >= 0.0f && time <= lengths[i]) {
                    fraction += time / lengths[i] * weights[i];
                    total += weights[i];
                }
            }
        }
        if (total > 0.0f)
            fraction /= total;
        else
            fraction = 2.0f;
        if (*last >= 0 || fraction >= from) {
            if (fraction <= to || (includeEnd && fraction <= 1.0f)) {
                found[(*foundCount)++] = index;
                *last = index;
                if (lists[0]->GetEvent(index)->GetTransformEvent())
                    anyPlaced = 1;
            } else {
                done = 1;
            }
        }
    }
    return anyPlaced;
}

// The state record with this name hash.
cState* cAnimationNode::FindState(unsigned int state)
{
    return cState::Find(state);
}

// Supplies the heading in radians for comparing animation directions.
float cAnimationNode::GetHeading()
{
    return mHeading;
}

// Updates the heading used by animation selection.
void cAnimationNode::SetHeading(float heading)
{
    mHeading = heading;
}

// An idle node counts as empty.
float cAnimationNode::GetAnimationTime(int entry)
{
    switch (entry) {
    case 1:
        entry = (mSlot + 1) % 3;
        break;
    case 2:
        entry = (mSlot + 2) % 3;
        break;
    case 0:
    default:
        entry = mSlot;
        break;
    }
    float time = mActive && mSlots[entry].GetInUse() ? mSlots[entry].mTime : -1.0f;
    return time;
}

// How many animations the last update played.
int cAnimationNode::GetPlaybackCount()
{
    return mPlaybacks.mCount;
}

// Only looks at the first animation, whatever the count.
int cAnimationNode::HasAbsoluteTranslation()
{
    int count = mPlaybacks.mCount;
    const cWarpPlayback* playback = mPlaybacks.mEntries;
    for (int i = 0; i < count; ++i) {
        if (playback->mAbsTrans)
            return 1;
    }
    return 0;
}

// The choosers read it through the player.
void cAnimationNode::SetSlotAge(int slot)
{
    if (slot == mSlot)
        mSlotAge = 0;
    else if (slot == (mSlot + 2) % 3)
        mSlotAge = 2;
    else if (slot == (mSlot + 1) % 3)
        mSlotAge = 1;
    else
        mSlotAge = -1;
}

// A zero input leaves the current animation selection code in place.
void cAnimationNode::SetAnimationCode(int code)
{
    if (code) {
        mAnimationCode = code;
    }
}

// The short form selects with the two optional inputs cleared.
int cChooser::Choose(cChoice* choice, cChooseContext* context, int b, int c)
{
    return Choose(choice, context, 0, b, c, 0);
}

// Finishes a choice. Where the chooser picked a container, the container's own choice takes its
// place. An animation listed twice is played once with both shares, and the one with the largest
// share goes first.
int cChooser::Finish(cChoice* choice, cChooseContext* context, int a, int b, int c, int d)
{
    cChoice result;
    cChoice picked;
    int count = choice->mAssetCount;
    int chosen = 1;
    int changed = 0;
    int i;
    int j;
    result = *choice;
    for (i = 0; chosen && i < count; ++i) {
        chosen = result.mAssets[i]->GetAsset()->Choose(&picked, context, a, b, c, d);
        if (picked.mAssetCount) {
            result.mAssets[i] = picked.mAssets[0];
            changed = 1;
            if (picked.mAssetCount > 1) {
                float weight = result.mWeights[i];
                result.mWeights[i] = picked.mWeights[0] * weight;
                for (j = 1; j < picked.mAssetCount; ++j) {
                    result.mAssets[result.mAssetCount] = picked.mAssets[j];
                    result.mWeights[result.mAssetCount] = picked.mWeights[j] * weight;
                    ++result.mAssetCount;
                }
            }
            if (picked.mFit.mHasTurn) {
                result.mFit.mHasTurn = 1;
                result.mFit.mTurnStart = picked.mFit.mTurnStart;
                result.mFit.mTurnEnd = picked.mFit.mTurnEnd;
                result.mFit.mTurn = picked.mFit.mTurn;
            }
            if (picked.mFit.mHasRate) {
                result.mFit.mHasRate = 1;
                result.mFit.mRateStart = picked.mFit.mRateStart;
                result.mFit.mRateEnd = picked.mFit.mRateEnd;
                result.mFit.mRate = picked.mFit.mRate;
            }
            if (picked.mFit.mHasOffset) {
                result.mFit.mHasOffset = 1;
                result.mFit.mOffsetStart = picked.mFit.mOffsetStart;
                result.mFit.mOffsetEnd = picked.mFit.mOffsetEnd;
                result.mFit.mOffset = picked.mFit.mOffset;
            }
        }
    }
    if (chosen) {
        if (changed)
            *choice = result;
        for (i = 0; i < choice->mAssetCount; ++i) {
            for (j = i + 1; j < choice->mAssetCount; ++j) {
                if (choice->mAssets[i]->GetAsset()->GetAnimation()->GetAnimName() ==
                    choice->mAssets[j]->GetAsset()->GetAnimation()->GetAnimName()) {
                    choice->mWeights[i] += choice->mWeights[j];
                    --choice->mAssetCount;
                    if (j < choice->mAssetCount) {
                        choice->mWeights[j] = choice->mWeights[choice->mAssetCount];
                        choice->mAssets[j] = choice->mAssets[choice->mAssetCount];
                        --j;
                    }
                }
            }
        }
        if (choice->mAssetCount > 1) {
            if (choice->mWeights[1] > choice->mWeights[0]) {
                cAnimAsset* asset = choice->mAssets[1]->GetAsset();
                float weight = choice->mWeights[1];
                choice->mAssets[1] = choice->mAssets[0];
                choice->mAssets[0] = asset;
                choice->mWeights[1] = choice->mWeights[0];
                choice->mWeights[0] = weight;
            }
            if (choice->mAssetCount > 2 && choice->mWeights[2] > choice->mWeights[0]) {
                cAnimAsset* asset = choice->mAssets[2]->GetAsset();
                float weight = choice->mWeights[2];
                choice->mAssets[2] = choice->mAssets[0];
                choice->mAssets[0] = asset;
                choice->mWeights[2] = choice->mWeights[0];
                choice->mWeights[0] = weight;
            }
        }
    }
    return chosen;
}

// A named animation may be stored directly or in a subcontainer.
cAnimAsset* cAnimAsset::Find(unsigned int nameHash)
{
    const char* typeName = "cAnimation";
    cAnimAsset* asset = (cAnimAsset*)cTunablesList::Get()->Find(typeName, nameHash);
    if (!asset) {
        typeName = "cSubContainer";
        asset = (cAnimAsset*)cTunablesList::Get()->Find(typeName, nameHash);
    }
    return asset;
}

// Only the owners need clearing.
cChooseCache::cChooseCache()
{
    for (int slot = 0; slot < ENTRY_COUNT; ++slot)
        mEntries[slot].mContext = 0;
}

// Looks up the partner stored at this owner's requested index.
cChooseContext* cChooseCache::Get(cChooseContext* context, int index)
{
    for (int slot = 0; slot < ENTRY_COUNT; ++slot) {
        if (mEntries[slot].mContext == context) {
            return mEntries[slot].mPartners[index];
        }
    }
    return 0;
}

// Reuses an owner's entry, takes an empty one, or replaces the first entry.
int cChooseCache::Remember(cChooseContext* context, int count, cChooseContext* const* partners)
{
    int selected = -1;
    int slot = 0;
    for (; slot < ENTRY_COUNT && selected < 0; ++slot) {
        if (mEntries[slot].mContext == context) {
            selected = slot;
        }
    }
    slot = 0;
    if (selected < 0) {
        for (; slot < ENTRY_COUNT && selected < 0; ++slot) {
            if (!mEntries[slot].mContext) {
                selected = slot;
            }
        }
        if (selected < 0) {
            selected = 0;
        }
    }
    for (int index = 0; index < count; ++index) {
        mEntries[selected].mPartners[index] = partners[index];
    }
    mEntries[selected].mCount = count;
    mEntries[selected].mContext = context;
    return 1;
}

// Releases the owner's entry for the next selection.
void cChooseCache::Forget(cChooseContext* context)
{
    for (int slot = 0; slot < ENTRY_COUNT; ++slot) {
        if (mEntries[slot].mContext == context) {
            mEntries[slot].mContext = 0;
        }
    }
}

// Checks each live entry for the partner and returns its owner.
cChooseContext* cChooseCache::FindOwner(cChooseContext* partner)
{
    for (int slot = 0; slot < ENTRY_COUNT; ++slot) {
        if (mEntries[slot].mContext) {
            for (int index = 0; index < mEntries[slot].mCount; ++index) {
                if (mEntries[slot].mPartners[index] == partner) {
                    return mEntries[slot].mContext;
                }
            }
        }
    }
    return 0;
}

// Registers the connection and initializes its shared boundary-state names.
cConnection::cConnection() : cAnimationConnection(lbl_8069595C)
{
    lbl_806242B0 = HashString(lbl_80605BB0, 0);
    lbl_806242B4 = HashString(lbl_80605BB8, 0);
    lbl_806242B8 = HashString(lbl_80605BBC, 0);
    mHasBlendTransitions = mTransitionsResolved = mDestination = 0;
}

// Exposes the fields the tuning registry can load.
void cConnection::Register()
{
    AddHash(lbl_80605BCC, &mDestination);
    AddParsable(lbl_80605BD0, lbl_80605BDC, &mTransitions, 0);
}

// Allocates a new record on the main heap.
cTunables* cConnection::Create()
{
    return new (cMemHeap::sMain) cConnection;
}

// Finds a registered connection by its name hash.
cConnection* cConnection::Find(unsigned int name)
{
    return (cConnection*) cTunablesList::Get()->Find(lbl_8069595C, name, 0);
}

// Finds the first transition name registered for this key.
unsigned int cConnection::GetTransitionName(unsigned int key)
{
    return mTransitions.GetNameHash(key, 0);
}

// Resolves and inspects the connection's blend metadata only on first use.
void cConnection::ResolveTransitions()
{
    if (!mTransitionsResolved) {
        mTransitionsResolved = 1;
        cAnimPairList& transitions = mTransitions;
        transitions.Resolve(cTransition::GetTypeName());
        int count = transitions.Count();
        mHasBlendTransitions = 0;
        int index = count - 1;
        if (count) {
            do {
                cTransition* transition = (cTransition*)transitions.GetAt(index);
                mHasBlendTransitions = transition->GetBlendStart() > cTransition::kAtEvent;
            } while (!mHasBlendTransitions && index--);
        }
    }
}

// Resolves transition names before checking for an explicit blend start.
int cConnection::HasBlendTransitions()
{
    ResolveTransitions();
    return mHasBlendTransitions;
}

// Resolves transition names and returns the first transition for this key.
cTransition* cConnection::GetTransition(unsigned int key)
{
    ResolveTransitions();
    return (cTransition*)mTransitions.Get(key, 0);
}

// Invalidates the resolved transitions so they can be read again.
void cConnection::OnLoaded(unsigned int nameHash)
{
    mTransitionsResolved = 0;
}

// Starts with empty transition and chooser caches.
cConduit::cConduit() : cAnimationConnection(lbl_80695960)
{
    mHasBlendTransitions = mTransitionsResolved = 0;
    mChooser = 0;
}

// Exposes the fields the tuning registry can load.
void cConduit::Register()
{
    AddParsable(lbl_80605BD0, lbl_80605BDC, &mTransitions, 0);
    AddParsable(lbl_80605BE8, lbl_80605BE8, &mPaths, 0);
    AddHash(lbl_80605BF0, &mChooserName);
}

// Allocates a new record on the main heap.
cTunables* cConduit::Create()
{
    return new (cMemHeap::sMain) cConduit;
}

// Finds the first transition name registered for this key.
unsigned int cConduit::GetTransitionName(unsigned int key)
{
    return mTransitions.GetNameHash(key, 0);
}

// Resolves and inspects the conduit blend metadata only on first use.
void cConduit::ResolveTransitions()
{
    if (!mTransitionsResolved) {
        mTransitionsResolved = 1;
        cAnimPairList& transitions = mTransitions;
        transitions.Resolve(cTransition::GetTypeName());
        int count = transitions.Count();
        mHasBlendTransitions = 0;
        int index = count - 1;
        if (count) {
            do {
                cTransition* transition = (cTransition*)transitions.GetAt(index);
                mHasBlendTransitions = transition->GetBlendStart() > cTransition::kAtEvent;
            } while (!mHasBlendTransitions && index--);
        }
    }
}

// Resolves transition names before checking for an explicit blend start.
int cConduit::HasBlendTransitions()
{
    ResolveTransitions();
    return mHasBlendTransitions;
}

// Resolves transition names and returns the first transition for this key.
cTransition* cConduit::GetTransition(unsigned int key)
{
    ResolveTransitions();
    return (cTransition*)mTransitions.Get(key, 0);
}

// Invalidates the resolved transitions so they can be read again.
void cConduit::OnLoaded(unsigned int nameHash)
{
    mTransitionsResolved = 0;
}

// Asks the chooser where to go: to the state it picks, or else along the path for this key.
unsigned int cConduit::GetDestination(unsigned int key, cChooseContext* context)
{
    if (!mChooser)
        mChooser = (cChooser*)cTunablesList::Get()->FindValue(mChooserName);
    cChoice choice;
    mChooser->Choose(&choice, context, 0, 0);
    if (choice.mAssetCount != 1)
        return mPaths.GetNameHash(key, 0);
    return choice.mAssets[0]->GetState()->mNameHash;
}

// Starts with no transition markers and zero blend timing.
cTransition::cTransition() : cTunables(lbl_80695964)
{
    mToOffset = 0.0f;
    mBlendDuration = 0.0f;
    mBlendFunction = 0;
    mBlendStart = kAtEvent;
    mToEvent = 0;
    mFromEvent = 0;
}

// Exposes the fields the tuning registry can load.
void cTransition::Register()
{
    AddHash(lbl_80605C00, &mFromEvent);
    AddHash(lbl_80605C0C, &mToEvent);
    AddFloat(lbl_80605C14, &mBlendDuration, 0, 0);
    AddFloat(lbl_80605C24, &mToOffset, 0, 0);
    AddInt(lbl_80605C30, &mBlendFunction, 0, 0);
    AddInt(lbl_80605C44, &mBlendStart, 0, 0);
}

// Allocates a new record on the main heap.
cTunables* cTransition::Create()
{
    return new (cMemHeap::sMain) cTransition;
}

// Returns the four settings that control blend timing.
void cTransition::GetBlend(float* duration, float* offset, int* start, int* function)
{
    *duration = mBlendDuration;
    *offset = mToOffset;
    *start = mBlendStart;
    *function = mBlendFunction;
}

// Starts without a name, a connection or a known length.
cAnimation::cAnimation() : cAnimAsset(lbl_80695968)
{
    mFirstPlace = -1;
    mFrameCount = 0;
    mConnectionsResolved = 0;
    mStartsAtZero = 0;
    mAnimName = 0;
    mAnimInfo = 0;
}

// Registers the two animation identifiers and its keyed connection list.
void cAnimation::Register()
{
    AddHash(lbl_80605C50, &mAnimName);
    AddHash(lbl_80605C5C, &mAnimFullName);
    AddParsable(lbl_80605C6C, lbl_80605C7C, &mConnections, 0);
}

// Releases the connection list with the record.
cAnimation::~cAnimation()
{
}

// Invalidates cached connection resolution.
void cAnimation::OnLoaded(unsigned int nameHash)
{
    mConnectionsResolved = 0;
}

// The registry creates animation records on the main heap.
cTunables* cAnimation::Create()
{
    return new (cMemHeap::sMain) cAnimation;
}

// Copies the whole record; both share the connection list.
void cAnimation::CopyTo(cAnimation* destination)
{
    *destination = *this;
}

// Resolves the connection keys and binds the animation metadata on demand.
void cAnimation::ResolveConnections()
{
    if (!mConnectionsResolved) {
        cAnimPairList& connections = mConnections;
        connections.Resolve(cConnection::GetTypeName());
        mConnectionsResolved = 1;
        mAnimInfo = cAnimInfo::Find(mAnimFullName);
        cHashTable* map = connections.mMap;
        if (map) {
            cAnimationRegistryMapper mapper;
            map->RemapHashes(mapper);
        }
    }
}

// Asks the game for the animation's length the first time.
int cAnimation::GetFrameCount()
{
    if (!mConnectionsResolved)
        ResolveConnections();
    if (!mFrameCount)
        mFrameCount = (int)gAnimationProvider->QueryAnimationDuration(GetAnimName());
    return mFrameCount;
}

// Resolves connection names before looking for a keyed edge.
cConnection* cAnimation::FindConnection(unsigned int key)
{
    ResolveConnections();
    return (cConnection*)mConnections.Get(key, 0);
}

// Gives the name, the settings and the fit of the animation. It is always one record.
int cAnimation::Describe(cWarpPlayback* playback, int capacity)
{
    if (capacity) {
        playback->mAnimName = GetAnimName();
        playback->mInfo = GetAnimInfo();
        playback->mEvents = &playback->mInfo->GetEvents();
        return 1;
    }
    return 0;
}

// Where one node is in a whole frame is noted, so that asking for it again is quick. When option 1
// is set, the places are taken from where the hips are in the first frame.
int cAnimation::GetNodePositions(cChooseContext* context, int count, int* nodes, float time,
                                 COORD3* positions, float* angles, int option)
{
    COORD3 position;
    short index = mFirstPlace;
    short* link = &mFirstPlace;
    int found = 0;
    cNodePlace* place = 0;
    int first = 0;
    if (mStartsAtZero && time == 0.0f && nodes[0] == context->GetHipsNodeIndex()) {
        if (positions)
            *positions = gZeroCoord3;
        if (angles)
            *angles = 0.0f;
        if (count == 1)
            return 1;
        --count;
        ++nodes;
        if (positions)
            ++positions;
        if (angles)
            ++angles;
        first = -1;
    }
    if (count == 1) {
        if (index != -1)
            place = &lbl_8069596C[index];
        while (index != -1 && !found && time >= place->mFrame) {
            if (nodes[0] == place->mNode && time == place->mFrame) {
                found = 1;
            } else {
                link = &place->mNext;
                index = *link;
                place = &lbl_8069596C[index];
            }
        }
    }
    if (count) {
        if (!found) {
            int mirrored = 0;
            place = &lbl_8069596C[gNodePlaceCount];
            ResolveConnections();
            if (mAnimInfo->IsMirrored() || context->IsFlipped())
                mirrored = 1;
            COORD4 quats[6];
            ((cWarpObject*)context->GetAuxiliaryAnimationNode())
                ->SampleNodes(mAnimName, count, nodes, time, mirrored,
                              positions ? positions : &position, quats, 0, 0, 0, 0.0f, 1);
            if (positions)
                position = *positions;
            float heading = QuaternionRoll(AsQuat(quats[0]));
            place->SetHeading(heading);
            place->mX = (short)position.x;
            place->mHeight = (signed char)position.y;
            place->mZ = (short)position.z;
            if (time == 0.0f &&
                (nodes[0] == context->GetHipsNodeIndex() ||
                 nodes[0] == context->GetTrajectoryNodeIndex()) &&
                Abs(place->GetHeading()) < 0.1f &&
                position.x * position.x + position.z * position.z < 9.0f) {
                mStartsAtZero = 1;
                if (positions)
                    *positions = gZeroCoord3;
                if (angles)
                    *angles = 0.0f;
            } else {
                if (angles)
                    *angles = place->GetHeading();
                if (positions) {
                    positions->x = place->mX;
                    positions->y = place->mHeight;
                    positions->z = place->mZ;
                }
                short frame = (short)(time + 0.0001f);
                if (Abs(time - frame) < 0.0001f && count == 1 && !(option & 2) &&
                    gNodePlaceCount + 1 < cNodePlace::kCount) {
                    if (!gNodePlaceCount) {
                        for (int i = 0; i < cNodePlace::kCount; ++i)
                            lbl_8069596C[i].mNode = -1;
                    }
                    index = gNodePlaceCount;
                    place->mNext = *link;
                    *link = index;
                    place->mNode = nodes[0];
                    place->mFrame = frame;
                    ++gNodePlaceCount;
                }
            }
        } else {
            if (positions) {
                positions->x = place->mX;
                positions->y = place->mHeight;
                positions->z = place->mZ;
            }
            if (angles)
                *angles = place->GetHeading();
        }
    }
    if (option & 1) {
        COORD3 start;
        float startAngle;
        GetNodePosition(context, context->GetHipsNodeIndex(), 0.0f, &start, &startAngle, 0);
        if (angles)
            *angles -= startAngle;
        if (positions) {
            for (int i = first; i < count; ++i) {
                SubtractFrom(positions[i], start);
            }
        }
    }
    return 1;
}

// Starts without connections or warps, in the default action state.
cState::cState() : cAnimRecord(lbl_80699B0C)
{
    mWarpCount = 0;
    mConnectionsResolved = 0;
    mActionState = gDefaultActionState;
    mAbsTrans = false;
    mSnapDefault = false;
    mIsGameState = false;
    mNameHash = 0;
}

// Links state properties and owned record lists to the tuning parser.
void cState::Register()
{
    AddBool(lbl_80605CAC, &mIsGameState, 0, 0);
    AddParsable(lbl_80605BE8, lbl_80605BE8, &mPairs, 0);
    AddHash(lbl_80605BF0, &mChooserListName);
    AddParsable(lbl_80605CB8, lbl_80605CBC, this, 0);
    AddBool(lbl_80605CC8, &mAbsTrans, lbl_806059E8, lbl_806059EC);
    AddBool(lbl_80605CD4, &mSnapDefault, lbl_806059E8, lbl_806059EC);
    AddEnum(lbl_80605CE0, &mActionState, gLibraryActionStateNames, 0);
}

// Releases the connection list with the record.
cState::~cState()
{
}

// Looks up an animation state by its record-name hash.
cState* cState::Find(unsigned int nameHash)
{
    return (cState*)cTunablesList::Get()->Find(lbl_80699B0C, nameHash, 0);
}

// The registry creates graph states on the main heap.
cTunables* cState::Create()
{
    return new (cMemHeap::sMain) cState;
}

// Copies the whole record; CopyOwnedDataTo then gives the copy its own lists.
void cState::CopyTo(cState* destination)
{
    *destination = *this;
}

void cState::OnLoaded(unsigned int nameHash)
{
    mNameHash = nameHash;
}

// Copies the connection list so both states own their maps.
void cState::CopyOwnedDataTo(cTunables* destination)
{
    static_cast<cState*>(destination)->mPairs.CopyFrom(mPairs);
}

// Returns the resolved connections for a state key.
int cState::FindConnections(unsigned int key, cTunables** connections, int capacity)
{
    if (!mConnectionsResolved) {
        mConnectionsResolved = 1;
        cAnimPairList& pairs = mPairs;
        pairs.Resolve(GetName());
    }
    return mPairs.Collect(key, connections, capacity);
}

// Appends comma-separated warp names while this state has room to store them.
void cState::Parse(const char* text, int size)
{
    const char* name;
    int length;
    while (SplitToken(&text, &size, ',', &name, &length), length) {
        if (mWarpCount < 3) {
            unsigned int hash = HashString(name, length);
            mWarpNames[mWarpCount++] = hash;
        }
    }
}

// Reads "name, name, ..." or, when keyedPairs is set, "key, name, key, name, ...". The name listed
// under defaultToken is not put in the table; its hash is returned. Everything after a # is left
// out.
unsigned int ParsePairs(char* text, int size, cHashTable** map, int keyedPairs, const char*,
                        const char* defaultToken)
{
    const char* cursor = text;
    int remaining = size;
    const char* token;
    int length;
    const char* name;
    int nameLength;
    unsigned int defaultName = 0;
    int count = 0;
    int defaultLength = 0;
    char* comment = strchr(text, '#');
    if (comment)
        *comment = 0;
    while (SplitToken(&cursor, &remaining, ',', &token, &length), length)
        ++count;
    if (count) {
        if (keyedPairs && (count & 1) == 0)
            count >>= 1;
        if (defaultToken) {
            defaultLength = strlen(defaultToken);
            if (count == 1) {
                cursor = text;
                remaining = size;
                SplitToken(&cursor, &remaining, ',', &token, &length);
                if (defaultLength == length && !strncmp(token, defaultToken, defaultLength)) {
                    SplitToken(&cursor, &remaining, ',', &name, &nameLength);
                    defaultName = HashString(name, nameLength);
                }
            }
        }
        if (!defaultName) {
            if (*map) {
                delete *map;
                *map = 0;
            }
            *map = new ((cMemHeap*)((unsigned int)cMemHeap::sMain | 0x100))
                cHashTable(count, (cMemHeap*)((unsigned int)cMemHeap::sMain | 0x100), 1, lbl_80605CEC, 100);
            cursor = text;
            remaining = size;
            for (;;) {
                SplitToken(&cursor, &remaining, ',', &token, &length);
                if (length) {
                    if (!keyedPairs) {
                        (*map)->SetEntry(0, 0, token, length);
                    } else {
                        SplitToken(&cursor, &remaining, ',', &name, &nameLength);
                        if (defaultToken && defaultLength == length &&
                            !strncmp(token, defaultToken, defaultLength))
                            defaultName = HashString(name, nameLength);
                        else
                            (*map)->SetEntry(HashString(name, nameLength), 0, token, length);
                    }
                } else {
                    break;
                }
            }
        }
    }
    if (comment)
        *comment = '#';
    return defaultName;
}

// Starts without a default name, resolved animation or keyed entries.
cAnimPairList::cAnimPairList()
{
    mMap = 0;
    mDefaultName = 0;
    mDefault = 0;
}

// Replaces the map when the copied list has one and copies its default record.
void cAnimPairList::CopyFrom(const cAnimPairList& input)
{
    if (input.mMap) {
        if (mMap) {
            delete mMap;
            mMap = 0;
        }
        mMap = new ((cMemHeap*)((unsigned int)cMemHeap::sMain | 0x100))
            cHashTable(*input.mMap, (cMemHeap*)0x100, lbl_80605CEC, 170);
    }
    mDefaultName = input.mDefaultName;
    mDefault = input.mDefault;
}

// Releases the pair list's lookup table.
cAnimPairList::~cAnimPairList()
{
    if (mMap) {
        for (int index = 0; index < mMap->GetCount(); ++index) {
            mMap->GetFirstValueAt(index);
        }
        delete mMap;
        mMap = 0;
    }
}

// Reads the keyed paths and retains the default by name until resolution.
void cAnimPairList::Parse(const char* text, int size)
{
    mDefaultName = ParsePairs(const_cast<char*>(text), size, &mMap, 1, "cPathList", gPairListDefaultToken);
}

// Uses the stored name hash before it is resolved to an animation record.
unsigned int cAnimPairList::GetNameHash(unsigned int key, int offset)
{
    if (mMap) {
        int index;
        int count = mMap->Find(index, key);
        if (count && count > offset) {
            int nameHash;
            int value;
            index += offset;
            mMap->GetValues(nameHash, value, index);
            return nameHash;
        }
    }
    return mDefaultName;
}

// A key can name several animations. An absent entry uses the default.
cAnimAsset* cAnimPairList::Get(unsigned int key, int offset)
{
    if (mMap) {
        int index;
        int count = mMap->Find(index, key);
        if (count && count > offset) {
            int nameHash;
            int value;
            index += offset;
            mMap->GetValues(nameHash, value, index);
            return (cAnimAsset*)value;
        }
    }
    return mDefault;
}

// Copies this key's record pointers up to the supplied capacity, if nonzero.
int cAnimPairList::Collect(unsigned int key, cTunables** records, int capacity)
{
    if (mMap) {
        int index;
        int count = mMap->Find(index, key);
        if (capacity && count > capacity)
            count = capacity;
        for (int i = 0; i < count; ++i) {
            int name, record;
            mMap->GetValues(name, record, index);
            records[i] = (cTunables*)record;
            ++index;
        }
        return count;
    }
    *records = mDefault;
    return mDefault != 0;
}

// An unparsed list has no keyed entries.
int cAnimPairList::Count()
{
    return mMap ? mMap->GetCount() : 0;
}

// Looks up an entry directly when the caller already has an index.
cAnimAsset* cAnimPairList::GetAt(int index)
{
    cAnimAsset* asset;
    if (!mMap) {
        asset = mDefault;
    } else {
        int nameHash;
        int value;
        mMap->GetValues(nameHash, value, index);
        asset = (cAnimAsset*)value;
    }
    return asset;
}

// Resolves names for one record class and preserves any entries it cannot supply.
void cAnimPairList::Resolve(const char* typeName)
{
    cTunablesList* list = cTunablesList::Get();
    if (mMap) {
        int index = mMap->GetCount();
        while (index) {
            --index;
            int nameHash;
            int value;
            mMap->GetValues(nameHash, value, index);
            value = (int)list->Find(typeName, nameHash);
            if (value)
                mMap->SetValues(nameHash, value, index);
        }
    }
    cAnimAsset* defaultAsset = (cAnimAsset*)list->Find(typeName, mDefaultName);
    if (defaultAsset)
        mDefault = defaultAsset;
}

// A subcontainer resolves its chooser list on first use.
cSubContainer::cSubContainer() : cAnimAsset(lbl_80699B10), mChooserList(0)
{
}

// Exposes the chooser-list name used when the subcontainer is first opened.
void cSubContainer::Register()
{
    AddHash(lbl_80605BF0, &mChooserListName);
}

// Finds the container's chooser on first use and passes the question on to it.
int cSubContainer::Choose(cChoice* choice, cChooseContext* context, int mode, int b, int c, int d)
{
    if (!mChooserList)
        mChooserList = (cChooser*)cTunablesList::Get()->FindValue(mChooserListName);
    int result = 0;
    cChoice picked;
    if (mode == kChooseUpdate)
        result = mChooserList->UpdateChoice(&picked, context);
    else if (mode == kChooseFirst)
        result = mChooserList->Choose(&picked, context, b, c);
    else if (mode == kChooseAgain)
        result = mChooserList->ChooseAgain(&picked, context);
    else
        result = mChooserList->ChooseForEvent(&picked, context, d);
    if (result)
        *choice = picked;
    return result;
}

// The registry creates subcontainer records on the main heap.
cTunables* cSubContainer::Create()
{
    return new (cMemHeap::sMain) cSubContainer;
}

// Copies the chooser too, so the copy does not look it up again.
void cSubContainer::CopyTo(cSubContainer* destination)
{
    *destination = *this;
}

// The container keeps nothing of the name it was found by.
void cSubContainer::OnLoaded(unsigned int nameHash)
{
}

// How much of a part of the animation, from rangeStart to rangeEnd, a step covers makes the
// time that the step takes at another speed.
float GetRateFactor(float start, float step, float rangeStart, float rangeEnd, float rate)
{
    if (start < rangeEnd && start + step > rangeStart) {
        float end = Smaller(start + step, rangeEnd);
        float begin = Larger(start, rangeStart);
        float part = (end - begin) / step;
        part = 1.0f - part + part / rate;
        return part;
    }
    return 1.0f;
}

// Shares the offset and the turn out over their parts of the animation.
void GetFitStep(const cChoiceFit* fit, COORD3* offset, float* turn, float start, float step)
{
    float end = start + step;
    if (fit->mHasOffset && end > fit->mOffsetStart) {
        float part = 0.0f;
        if (start < fit->mOffsetEnd) {
            float last = Smaller(end, fit->mOffsetEnd);
            float first = Larger(start, fit->mOffsetStart);
            part = (last - first) / (fit->mOffsetEnd - fit->mOffsetStart);
        }
        *offset = Scale(fit->mOffset, part);
    }
    if (fit->mHasTurn && end > fit->mTurnStart) {
        float part = 0.0f;
        if (start < fit->mTurnEnd) {
            float last = Smaller(end, fit->mTurnEnd);
            float first = Larger(start, fit->mTurnStart);
            part = (last - first) / (fit->mTurnEnd - fit->mTurnStart);
        }
        *turn = part * fit->mTurn;
    }
}

int cAnimationNode::PlayAhead(cAnimationState* state, unsigned int animation, unsigned int event,
                              float* time, int flags)
{
    return PlayAhead(state, animation, event, time, 0, 0, 0, 0, 0, flags);
}

int cAnimationNode::PlayAhead(cAnimationState* state, unsigned int animation, unsigned int event,
                              float* time, COORD3* position, COORD3* angles,
                              cAnimationEvent** foundEvent, int flags)
{
    return PlayAhead(state, animation, event, time, 0, 0, position, angles, foundEvent, flags);
}

// Follows the graph from the state's animation to the asked one, as the player would, and then
// plays on to the event.
int cAnimationNode::PlayAhead(cAnimationState* state, unsigned int animation, unsigned int event,
                              float* time, int count, int* nodes, COORD3* positions,
                              COORD3* angles, cAnimationEvent** foundEvent, int flags)
{
    cChoice* choice = 0;
    Slot next;
    Slot slot;
    int adjusts = (flags & kAdjust) != 0;
    int needsPlace = 0;
    if (positions || angles || (flags & kMoveState))
        needsPlace = 1;
    int first = (state->mFlags & (cAnimationState::kHasTime | cAnimationState::kHasChoice |
                                   cAnimationState::kHasKind)) == 0;
    int timeUp = 0;
    float elapsed = 0.0f;
    if (!(flags & kLimitTime))
        *time = 0.0f;
    int hips = mContext->GetHipsNodeIndex();
    if (needsPlace && !count) {
        count = 1;
        nodes = &hips;
    }
    COORD3 ownPosition;
    if (!positions)
        positions = &ownPosition;
    COORD3 ownAngles;
    if (!angles)
        angles = &ownAngles;
    positions[0] = gZeroCoord3;
    *angles = gZeroCoord3;
    int i;
    for (i = 1; i < count; ++i)
        positions[i] = gZeroCoord3;
    if ((state->mFlags & cAnimationState::kHasAll) != cAnimationState::kHasAll) {
        if (!(state->mFlags & cAnimationState::kHasTransform)) {
            state->mTransform = *mContext->GetChooserTransform();
            float facing = mContext->GetHeading();
            float sine = sinf(facing);
            float cosine = cosf(facing);
            state->mTransform.m.m44[0][0] = cosine;
            state->mTransform.m.m44[0][1] = 0.0f;
            state->mTransform.m.m44[0][2] = -sine;
            state->mTransform.m.m44[1][0] = 0.0f;
            state->mTransform.m.m44[1][1] = 1.0f;
            state->mTransform.m.m44[1][2] = 0.0f;
            state->mTransform.m.m44[2][0] = sine;
            state->mTransform.m.m44[2][1] = 0.0f;
            state->mTransform.m.m44[2][2] = cosine;
        }
        if (!(state->mFlags & cAnimationState::kHasTime))
            state->mTime = mSlots[mSlot].mTime;
        if (!(state->mFlags & cAnimationState::kHasKind))
            state->mKindId = mKindId;
        if (!(state->mFlags & cAnimationState::kHasChoice)) {
            if (state->mFlags & cAnimationState::kHasKind) {
                LoadSlot(state->mKindId, &slot, mContext, 1, (int)state);
                choice = &slot.mChoice;
                state->mChoice = slot.mChoice;
                for (i = 0; i < Slot::kWarpCount; ++i)
                    state->mWarps[i] = slot.mWarps[i];
            } else if (mSlots[mSlot].mChoice.mAssetCount) {
                choice = &mSlots[mSlot].mChoice;
                state->mChoice = mSlots[mSlot].mChoice;
                for (i = 0; i < Slot::kWarpCount; ++i)
                    state->mWarps[i] = mSlots[mSlot].mWarps[i];
            } else if (mKindId) {
                LoadSlot(mKindId, &slot, mContext, 1, (int)state);
                choice = &slot.mChoice;
                state->mChoice = slot.mChoice;
                for (i = 0; i < Slot::kWarpCount; ++i)
                    state->mWarps[i] = slot.mWarps[i];
            }
        } else if (!(state->mFlags & cAnimationState::kHasWarps)) {
            for (i = 0; i < Slot::kWarpCount; ++i)
                state->mWarps[i] = 0;
        }
    }
    if (state->mFlags & cAnimationState::kHasChoice)
        choice = &state->mChoice;
    if (event == lbl_806242B0 && state->mKindId == animation)
        event = lbl_806242B8;
    next.mChoice.mAssetCount = 0;

    float unused = 0.0f; // Set in three places and never read.
    float start;
    float frames;
    MATRIX4 placement;
    MEM_clear(&placement, sizeof(placement));
    placement.m44[0][0] = placement.m44[1][1] = placement.m44[2][2] = placement.m44[3][3] = 1.0f;
    COORD3 position = gZeroCoord3;
    float heading = 0.0f;
    float seconds;
    float wait;
    float fraction = state->mTime;
    unsigned int kind = state->mKindId;
    cAnimation* current = 0;
    cAnimInfo* info = 0;
    int result = kReached;
    while (kind && kind != animation && (result & kReached) && !timeUp) {
        cTunables* connections[4];
        cAnimationConnection* connection;
        cTransition* transition;
        cState* from = cState::Find(kind);
        int connectionCount = from->FindConnections(animation, connections, 4);
        if (!choice->mAssetCount) {
            connection = 0;
        } else {
            current = choice->mAssets[0]->GetAsset()->GetAnimation();
            info = current->GetAnimInfo();
            frames = current->GetFrameCount() - 1.0f;
            wait = FindTransition(connections, connectionCount, info, current->GetAnimName(),
                                  fraction, fraction, &connection, &transition);
        }
        unsigned int nextKind;
        if (connection) {
            nextKind = connection->GetDestination(animation, mContext);
        } else {
            nextKind = animation;
            result = kReachedByCut;
            unused = 0.0f;
        }
        LoadSlot(nextKind, &next, mContext, 1, (int)state);
        if (!next.mChoice.mAssetCount) {
            result = kNothingToPlay;
            break;
        }
        for (i = 0; i < Slot::kWarpCount; ++i)
            state->mWarps[i] = next.mWarps[i];
        cAnimation* nextAnimation = next.mChoice.mAssets[0]->GetAsset()->GetAnimation();
        if (choice && !choice->mAssetCount) {
            result = kNothingToPlay;
            break;
        }
        if (connection) {
            int known = 1;
            cAnimationConnection* own =
                current->FindConnection((unsigned int)next.mChoice.mAssets[0]->GetAsset());
            if (own && own != connection) {
                transition = 0;
                known = 0;
            } else {
                own = connection;
            }
            GetTransitionTimes(own, transition, known, info, nextAnimation, frames, fraction,
                               &wait, &start);
        } else {
            if (from->mSnapDefault)
                wait = 0.0f;
            else if (FindStateConnection(from, kind))
                wait = 0.0f;
            else
                wait = (1.0f - fraction) * frames;
            start = 0.0f;
        }
        float frame = fraction * frames;
        if (wait > 0.0f && current) {
            seconds = wait / info->GetDataRate();
            if (adjusts) {
                for (i = 0; i < Slot::kWarpCount; ++i) {
                    if (state->mWarps[i])
                        state->mWarps[i]->SetTarget(mContext, (cChooseTarget*)state);
                }
                if (choice->mFit.mHasRate)
                    seconds *= GetRateFactor(fraction, wait / frames, choice->mFit.mRateStart,
                                             choice->mFit.mRateEnd, choice->mFit.mRate);
            }
            if ((flags & kLimitTime) && elapsed + seconds > *time) {
                float left = *time - elapsed;
                timeUp = 1;
                wait = left / seconds * wait;
                seconds = left;
            }
            if (needsPlace) {
                float to = floorf((frame + wait) * 10.0f + 0.5f) * 0.1f;
                if (to >= frames)
                    to = cAnimation::kEnd;
                *positions = gZeroCoord3;
                angles->y = 0.0f;
                if (adjusts)
                    GetFitStep(&choice->mFit, positions, &angles->y, fraction, wait / frames);
                MoveAhead(current, &first, frame, to, count ? count : 1, nodes, &heading,
                          &position, &placement, positions, &angles->y);
            }
        } else {
            seconds = 0.0f;
        }
        elapsed += seconds;
        if (timeUp) {
            fraction = (frame + wait) / frames;
        } else if (event == lbl_806242B8) {
            state->mTime += wait / frames;
            state->mFlags |= cAnimationState::kHasTime;
            break;
        } else {
            fraction = start;
            kind = nextKind;
        }
        state->mChoice = next.mChoice;
        choice = &state->mChoice;
        first = 0;
    }

    if (event != lbl_806242B8 && !timeUp) {
        if (event == lbl_806242B0) {
            state->mFlags |= cAnimationState::kHasTime;
            state->mTime = 0.0f;
        } else {
            if (!kind) {
                unused = 0.0f;
                LoadSlot(animation, &next, mContext, 1, (int)state);
                result = kReachedByCut;
                state->mChoice = next.mChoice;
                choice = &state->mChoice;
                for (i = 0; i < Slot::kWarpCount; ++i)
                    state->mWarps[i] = next.mWarps[i];
            }
            current = state->mChoice.mAssets[0]->GetAsset()->GetAnimation();
            info = current->GetAnimInfo();
            frames = current->GetFrameCount() - 1.0f;
            if (event != lbl_806242B4) {
                cAnimationEventList& events = info->GetEvents();
                int index = events.FindEventType(event);
                if (index >= 0) {
                    float frame = fraction * frames;
                    float to = events.GetEventTime(index);
                    if (flags & kEventEnd)
                        to += events.GetEventDuration(index);
                    float left = to - frame;
                    frame = floorf(frame * 10.0f + 0.5f) * 0.1f;
                    cAnimationEvent* found = events.GetEvent(index);
                    if (foundEvent)
                        *foundEvent = found;
                    cAnimationTransformEvent* transformEvent = found->GetTransformEvent();
                    if (left > 0.0f) {
                        float seconds = left / info->GetDataRate();
                        if (adjusts) {
                            for (i = 0; i < Slot::kWarpCount; ++i) {
                                if (state->mWarps[i])
                                    state->mWarps[i]->SetTarget(mContext, (cChooseTarget*)state);
                            }
                            if (choice->mFit.mHasRate)
                                seconds *= GetRateFactor(fraction, left / frames,
                                                         choice->mFit.mRateStart,
                                                         choice->mFit.mRateEnd,
                                                         choice->mFit.mRate);
                        }
                        if ((flags & kLimitTime) && elapsed + seconds > *time) {
                            float rest = *time - elapsed;
                            timeUp = 1;
                            left = rest / seconds * left;
                            seconds = rest;
                            to = frame + left;
                        }
                        if (needsPlace) {
                            for (i = 0; i < count; ++i) {
                                if (nodes[i] == mContext->GetTransformLimbNodeIndex())
                                    nodes[i] = transformEvent->GetTransformLimb();
                            }
                            *positions = gZeroCoord3;
                            angles->y = 0.0f;
                            if (adjusts)
                                GetFitStep(&choice->mFit, positions, &angles->y, fraction,
                                           left / frames);
                            MoveAhead(current, &first, frame, to, count, nodes, &heading,
                                      &position, &placement, positions, &angles->y);
                        }
                        elapsed += seconds;
                        state->mTime = to / frames;
                        state->mFlags |= cAnimationState::kHasTime;
                    } else if (flags & kElseEnd) {
                        event = lbl_806242B4;
                    } else {
                        result = kPassed;
                    }
                } else {
                    result = kNoEvent;
                }
            }
            if (event == lbl_806242B4) {
                float margin = 2.0f;
                if (info->GetPlayback()->mLoop)
                    margin = 0.0f;
                wait = (1.0f - fraction) * frames - margin;
                float seconds = wait / info->GetDataRate();
                if (adjusts) {
                    for (i = 0; i < Slot::kWarpCount; ++i) {
                        if (state->mWarps[i])
                            state->mWarps[i]->SetTarget(mContext, (cChooseTarget*)state);
                    }
                    if (choice->mFit.mHasRate)
                        seconds *= GetRateFactor(fraction, wait / frames, choice->mFit.mRateStart,
                                                 choice->mFit.mRateEnd, choice->mFit.mRate);
                }
                float to = cAnimation::kEnd;
                if ((flags & kLimitTime) && elapsed + seconds > *time) {
                    float rest = *time - elapsed;
                    timeUp = 1;
                    wait = rest / seconds * wait;
                    seconds = rest;
                    to = fraction * frames + wait;
                }
                elapsed += seconds;
                if (fraction < 1.0f && needsPlace) {
                    float frame = floorf(fraction * frames * 10.0f + 0.5f) * 0.1f;
                    *positions = gZeroCoord3;
                    angles->y = 0.0f;
                    if (adjusts)
                        GetFitStep(&choice->mFit, positions, &angles->y, fraction, wait / frames);
                    MoveAhead(current, &first, frame, to, count, nodes, &heading, &position,
                              &placement, positions, &angles->y);
                }
                state->mTime = 1.0f - 2.0f / frames;
                state->mFlags |= cAnimationState::kHasTime;
            }
        }
    }

    if (result & kReached) {
        if (needsPlace) {
            *positions = position;
            if ((flags & kOwnSpace) == 0) {
                for (i = 1; i < count; ++i) {
                    positions[i].x += position.x;
                    positions[i].z += position.z;
                    MATRIX4_vect3mult3(&positions[i], &state->mTransform.m, &positions[i]);
                }
                MATRIX4_vect3mult3(positions, &state->mTransform.m, positions);
            }
            angles->y = heading;
            // Asks for any other option, not for the lack of kOwnSpace as above: a caller that
            // wants its own space and more still gets the heading on the field.
            if (flags & ~kOwnSpace) {
                float facing =
                    -atan2f(state->mTransform.m.m44[0][2], state->mTransform.m.m44[0][0]);
                angles->y += facing;
            }
        }
        state->mFlags |= cAnimationState::kHasChoice | cAnimationState::kHasKind |
                         cAnimationState::kHasWarps;
        if (event == lbl_806242B8 || timeUp)
            state->mKindId = kind;
        else
            state->mKindId = animation;
        if (flags & kMoveState) {
            MATRIX4_vect3mult3(&position, &state->mTransform.m, &position);
            state->mTransform.m.m44[3][0] = state->mTransform.m.m44[3][1] =
                state->mTransform.m.m44[3][2] = 0.0f;
            state->mTransform.m.m44[3][3] = 1.0f;
            MATRIX4_mult(&state->mTransform.m, &placement, &state->mTransform.m);
            state->mTransform.m.m44[3][0] = position.x;
            state->mTransform.m.m44[3][1] = 0.0f;
            state->mTransform.m.m44[3][2] = position.z;
            state->mTransform.m.m44[3][3] = 1.0f;
            state->mFlags |= cAnimationState::kHasTransform;
        } else {
            state->mFlags = 0;
        }
    }
    *time = elapsed;
    if (timeUp && result == kReached)
        result = kReachedTimeUp;
    return result;
}

// The first body also makes what all of them share: the two work poses, the hands' bones and the
// four masks, which are the body without the face and the hands, the face, the two hands, and the
// hips with the player's path.
cWarpObject::cWarpObject(cChooseContext* context, EAGLAnim::Skeleton* skeleton, int hipsNode)
{
    mUnk10 = 0;
    mContext = context;
    mSkeleton = skeleton;
    int boneCount = skeleton->GetBoneCount();
    lbl_806EFC1C = boneCount * 12;
    lbl_806EFC20 = (lbl_806EFC1C + 3) / 4;
    mBoneCount = boneCount;
    int faceCount = gAnimationProvider->GetFaceNodeCount();
    int rightCount = gAnimationProvider->GetRightFingerNodeCount();
    int leftCount = gAnimationProvider->GetLeftFingerNodeCount();
    int i;
    if (!gWorkPoses[0]) {
        gWorkPoses[0] = new ((cMemHeap*)0x400) float[lbl_806EFC1C];
        gWorkPoses[1] = new ((cMemHeap*)0x400) float[lbl_806EFC1C];
        gWorkPoses[2] = new ((cMemHeap*)0x400) float[(leftCount + rightCount) * 12];
        skeleton->GetStillPose(gWorkPoses[0], 0);
        skeleton->GetStillPose(gWorkPoses[1], 0);
        MEM_copy(gWorkPoses[2],
                 &gWorkPoses[0][gAnimationProvider->GetRightThumbNodeIndex() * 12],
                 rightCount * 12 * sizeof(float));
        MEM_copy(&gWorkPoses[2][rightCount * 12],
                 &gWorkPoses[0][gAnimationProvider->GetLeftThumbNodeIndex() * 12],
                 leftCount * 12 * sizeof(float));
        GetBoneRotation(gWorkPoses[0], gAnimationProvider->GetLeftEyeNodeIndex(), &sLeftEyeTurn);
        if (gAnimationProvider->GetHatNodeIndex() != -1)
            GetBoneRotation(gWorkPoses[0], gAnimationProvider->GetHatNodeIndex(), &sHatTurn);
        lbl_80699B14[kBody].SetAll(true);
        for (i = gAnimationProvider->GetFirstFaceNodeIndex(); i < gAnimationProvider->GetFirstFaceNodeIndex() + faceCount; ++i) {
            lbl_80699B14[kFace].SetBone(i, true);
            lbl_80699B14[kBody].SetBone(i, false);
        }
        for (i = gAnimationProvider->GetRightThumbNodeIndex();
             i < gAnimationProvider->GetRightThumbNodeIndex() + rightCount; ++i) {
            lbl_80699B14[kHands].SetBone(i, true);
            lbl_80699B14[kBody].SetBone(i, false);
        }
        for (i = gAnimationProvider->GetLeftThumbNodeIndex();
             i < gAnimationProvider->GetLeftThumbNodeIndex() + leftCount; ++i) {
            lbl_80699B14[kHands].SetBone(i, true);
            lbl_80699B14[kBody].SetBone(i, false);
        }
        lbl_80699B14[kHipsAndPath].SetBone(gAnimationProvider->GetTrajectoryNodeIndex(), true);
        lbl_80699B14[kHipsAndPath].SetBone(gAnimationProvider->GetHipsNodeIndex(), true);
    }
    mPose = new ((cMemHeap*)0x400) float[lbl_806EFC1C];
    MEM_copy(mPose, gWorkPoses[0], lbl_806EFC1C * sizeof(float));
    mShownPose = new ((cMemHeap*)0x400) float[lbl_806EFC1C];
    MEM_copy(mShownPose, gWorkPoses[0], lbl_806EFC1C * sizeof(float));
    for (i = 0; i < kSlotCount; ++i) {
        mSlots[i].mKey = 0;
        mSlots[i].mAnimation = 0;
        mSlots[i].mAuxiliary = 0;
    }
    for (i = 0; i < kSlotCount; ++i) {
        mAlternateSlots[i].mKey = 0;
        mAlternateSlots[i].mAnimation = 0;
        mAlternateSlots[i].mAuxiliary = 0;
    }
}

// All poses, this player's and the shared ones, start as the bare skeleton stands.
void cWarpObject::ResetPose()
{
    mSkeleton->GetStillPose(gWorkPoses[0], 0);
    mSkeleton->GetStillPose(gWorkPoses[1], 0);
    mSkeleton->GetStillPose(mPose, 0);
    mSkeleton->GetStillPose(mShownPose, 0);
}

// Goes through both sets of slots without a visible effect.
void cWarpObject::PoseSlot9()
{
    int i;
    for (i = 0; i < kSlotCount; ++i) {
    }
    for (i = 0; i < kSlotCount; ++i) {
    }
}

// The shared poses go away with the first player that does.
cWarpObject::~cWarpObject()
{
    if (mPose) {
        delete[] mPose;
        mPose = 0;
    }
    if (mShownPose) {
        delete[] mShownPose;
        mShownPose = 0;
    }
    delete[] gWorkPoses[0];
    delete[] gWorkPoses[1];
    delete[] gWorkPoses[2];
    gWorkPoses[0] = 0;
    gWorkPoses[1] = 0;
    gWorkPoses[2] = 0;
    ReleaseAll();
}

// Each pass starts with all marks clear in its selected bank.
void cWarpObject::ClearSlotMarks(int flags)
{
    Slot* slots = mSlots;
    if (flags & kAlternateBank) {
        slots = mAlternateSlots;
    }
    for (int index = 0; index < kSlotCount; ++index) {
        slots[index].mMarked = 0;
    }
}

// Runs at the end of a pose, so an animation that is no longer played gives its memory back.
void cWarpObject::ReleaseUnmarked(int flags)
{
    Slot* slots = (flags & kAlternateBank) ? mAlternateSlots : mSlots;
    for (int i = 0; i < kSlotCount; ++i) {
        if (!slots[i].mMarked && slots[i].mKey) {
            gAnimationProvider->ReleaseAnimationResource(slots[i].mKey, slots[i].mAnimation,
                                                   slots[i].mAuxiliary);
            slots[i].mKey = 0;
            slots[i].mAnimation = 0;
            slots[i].mAuxiliary = 0;
        }
    }
}

// Prefers a free slot to one whose animation was not used in this pose.
int cWarpObject::TakeSlot(int flags)
{
    Slot* slots = (flags & kAlternateBank) ? mAlternateSlots : mSlots;
    int i;
    for (i = 0; i < kSlotCount; ++i) {
        if (!slots[i].mKey) {
            slots[i].mMarked = 1;
            return i;
        }
    }
    for (i = 0; i < kSlotCount; ++i) {
        if (!slots[i].mMarked) {
            gAnimationProvider->ReleaseAnimationResource(slots[i].mKey, slots[i].mAnimation,
                                                   slots[i].mAuxiliary);
            slots[i].mMarked = 1;
            slots[i].mKey = 0;
            slots[i].mAnimation = 0;
            slots[i].mAuxiliary = 0;
            return i;
        }
    }
    return -1;
}

// Returns -1 if the bank has no entry for the key.
int cWarpObject::MarkSlotByKey(int flags, unsigned int key, float)
{
    Slot* slots = (flags & kAlternateBank) ? mAlternateSlots : mSlots;
    for (int index = 0; index < kSlotCount; ++index) {
        if (key == slots[index].mKey) {
            slots[index].mMarked = 1;
            return index;
        }
    }
    return -1;
}

// The slots are marked as the animations are found again.
void cWarpObject::Begin(int flags)
{
    if (flags & kAlternateBank)
        mUnk10 = 0;
    else
        mUnk10 = 1;
    ClearSlotMarks(flags);
    mPosedParts = 0;
}

// After the second set the hands' bones go back as they were before it.
void cWarpObject::Finish(int flags)
{
    ReleaseUnmarked(flags);
    if ((flags & kAlternateBank) && mPosedParts) {
        int rightCount = gAnimationProvider->GetRightFingerNodeCount();
        int leftCount = gAnimationProvider->GetLeftFingerNodeCount();
        if (mPosedParts & 1) {
            MEM_copy(&gWorkPoses[0][gAnimationProvider->GetRightThumbNodeIndex() * 12], gWorkPoses[2],
                     rightCount * 12 * sizeof(float));
            MEM_copy(&gWorkPoses[0][gAnimationProvider->GetLeftThumbNodeIndex() * 12],
                     &gWorkPoses[2][rightCount * 12], leftCount * 12 * sizeof(float));
        }
        if (mPosedParts & 2) {
            MEM_copy(&gWorkPoses[1][gAnimationProvider->GetRightThumbNodeIndex() * 12], gWorkPoses[2],
                     rightCount * 12 * sizeof(float));
            MEM_copy(&gWorkPoses[1][gAnimationProvider->GetLeftThumbNodeIndex() * 12],
                     &gWorkPoses[2][rightCount * 12], leftCount * 12 * sizeof(float));
        }
    }
}

// Puts the eyes and the hat where the player's model has them.
void cWarpObject::PlaceFace(int level)
{
    cChooseContext* context = mContext;
    if (level == 0) {
        COORD3 left;
        COORD3 right;
        context->GetLeftEyePoint(&left);
        context->GetRightEyePoint(&right);
        ScaleBy(left, 4.235f);
        ScaleBy(right, 4.235f);
        SetBonePosition(mShownPose, gAnimationProvider->GetLeftEyeNodeIndex(), left);
        SetBonePosition(mShownPose, gAnimationProvider->GetRightEyeNodeIndex(), right);
    }
    int hat = gAnimationProvider->GetHatNodeIndex();
    if (hat != -1) {
        COORD3 scale;
        context->GetHatScale(&scale);
        SetBoneScale(mShownPose, hat, scale);
        if (!context->IsUnk71CPositive()) {
            COORD3 position;
            context->GetHatPoint(&position);
            ScaleBy(position, 4.235f);
            SetBonePosition(mShownPose, hat, position);
            SetBoneRotation(mShownPose, hat, sHatTurn);
        }
    }
}

// An animation that finds no slot is still timed: mMissing keeps its length.
int cWarpObject::LoadAnimations(int flags, cWarpPlayback* playbacks, int count, int* slots)
{
    int alternate = flags & kAlternateBank;
    int found = 1;
    Slot* bank = alternate ? mAlternateSlots : mSlots;
    int i;
    for (i = 0; i < count; ++i)
        slots[i] = MarkSlotByKey(flags, playbacks[i].mAnimName, playbacks[i].mFraction);
    for (i = 0; i < count; ++i) {
        if (slots[i] < 0) {
            int slot = TakeSlot(flags);
            if (slot < 0) {
                found = 0;
                mMissing.mDuration = 0.0f;
                mMissing.mAnimation = 0;
                mMissing.mAuxiliary = 0;
                mMissing.mKey = playbacks[i].mAnimName;
                cAnimationEventList& events = playbacks[i].mInfo->GetEvents();
                if (events.GetCount()) {
                    float time = events.GetEventTime(events.GetCount() - 1);
                    mMissing.mDuration = (int)(time + 1.0f);
                }
            } else {
                bank[slot].mDuration = 0.0f;
                bank[slot].mAnimation = 0;
                bank[slot].mAuxiliary = 0;
                gAnimationProvider->AcquireAnimationResource(playbacks[i].mAnimName,
                                                       &bank[slot].mDuration,
                                                       &bank[slot].mAnimation,
                                                       &bank[slot].mAuxiliary);
                if (!bank[slot].mAnimation)
                    found = 0;
                if (!alternate && bank[slot].mDuration == 0.0f) {
                    cAnimationEventList& events = playbacks[i].mInfo->GetEvents();
                    if (events.GetCount()) {
                        float time = events.GetEventTime(events.GetCount() - 1);
                        bank[slot].mDuration = (int)(time + 1.0f);
                    }
                }
                bank[slot].mKey = playbacks[i].mAnimName;
            }
            slots[i] = slot;
        }
    }
    return found;
}

// The first animation is read into one of the shared poses, each further one into the other; then
// the two are blended there. The last one is read into the body's own pose. A part of the body is
// made in the shared poses alone, and its bones are copied over.
void cWarpObject::Pose(cWarpPlayback* playbacks, int count, int flags, int part)
{
    float* pose = (flags & kAlternateBank) ? mShownPose : mPose;
    if (!count || gForceBindPoseAll || gForceBindPoseBody) {
        if (part == kBody) {
            mSkeleton->GetStillPose(pose, 0);
            if (gForceBindPoseBody)
                return;
        }
        if (!count || gForceBindPoseAll)
            return;
    }

    int work = 0;
    float total = 0.0f;
    float* workPose = 0;
    int mirrored = (flags & kAlternateBank) ? mContext->IsShownMirrored() : mContext->IsMirrored();
    if (part == kBody)
        mPlayback.Reset();
    int slots[cPlaybackList::kCapacity];
    COORD3 offset;
    if (!LoadAnimations(flags, playbacks, count, slots))
        return;
    Slot* bank = (flags & kAlternateBank) ? mAlternateSlots : mSlots;
    int i;
    for (i = 0; i < count; ++i) {
        const cAnimPlaybackSettings* settings = 0;
        float weight = playbacks[i].mWeight;
        float start = 0.0f;
        float length = bank[slots[i]].mDuration - 1.0f;
        float last = length;
        if (playbacks[i].mInfo)
            settings = playbacks[i].mInfo->GetPlayback();
        bool loops = settings && settings->mLoop; // Not used: the test below asks again.
        if (i == count - 1 && part == kBody) {
            workPose = pose;
        } else {
            workPose = gWorkPoses[work];
            if (part == kHands)
                mPosedParts |= 1 << work;
        }
        float from = playbacks[i].mLastFraction * length + start;
        float to = playbacks[i].mFraction * length + start;
        if (!(flags & (kMoving | kInPlace)))
            from = to;
        else if (to > last && settings && settings->mLoop)
            to = start + (to - last);
        int absTrans = playbacks[i].mAbsTrans;
        if (!lbl_806242A0)
            EvalAnimation(bank[slots[i]].mAnimation, bank[slots[i]].mAuxiliary, from, to, start,
                          length, workPose, part, absTrans && !(flags & kInPlace),
                          (flags & kWithHands) != 0);
        else
            EvalAnimation(bank[slots[i]].mAnimation, bank[slots[i]].mAuxiliary, from, to, start,
                          length, workPose, part, absTrans, (flags & kWithHands) != 0);
        bool mirror = settings->mMirror;
        if (mContext->IsFlipped())
            mirror = !mirror;
        if (mirror)
            mSkeleton->MirrorPose(0, gAnimationProvider->GetTrajectoryNodeIndex(), workPose, workPose,
                                  true);
        if (part == kBody) {
            if (!playbacks[i].mStarted) {
                COORD4 rotation;
                GetBoneRotation(workPose, gAnimationProvider->GetTrajectoryNodeIndex(), &rotation);
                playbacks[i].mPathHeading = QuaternionRoll(AsQuat(rotation));
                if (mirrored)
                    playbacks[i].mPathHeading = -playbacks[i].mPathHeading;
                if (playbacks[i].mFit.mHasTurn)
                    playbacks[i].mPathHeading += playbacks[i].mFit.mTurn;
                if (absTrans) {
                    COORD3 angles = mContext->GetAnimVector32C();
                    playbacks[i].mPathHeading = angles.y - playbacks[i].mPathHeading;
                    if (mirrored)
                        playbacks[i].mPathHeading = -playbacks[i].mPathHeading;
                }
                playbacks[i].mStarted = 1;
            }
            if (absTrans) {
                float heading = playbacks[i].mPathHeading;
                if (flags & kAlternateBank)
                    offset = mContext->GetAnimVector338();
                else
                    offset = mContext->GetAnimVector320();
                PlaceHips(heading, heading, workPose, mContext->GetModelScale(), offset, mirrored);
            } else {
                float heading = playbacks[i].mHeading - playbacks[i].mPathHeading;
                if (mirrored)
                    heading = -heading;
                if (flags & kInPlace)
                    offset = gZeroCoord3;
                else
                    offset = mContext->GetModelPosition();
                if ((flags & kMoving) && playbacks[i].mFit.mHasOffset &&
                    playbacks[i].mLastFraction >= playbacks[i].mFit.mOffsetStart &&
                    playbacks[i].mFraction <= playbacks[i].mFit.mOffsetEnd) {
                    COORD3 position;
                    GetBonePosition(pose, gAnimationProvider->GetHipsNodeIndex(), &position);
                    float share = 0.0f;
                    if (playbacks[i].mFit.mOffsetEnd == playbacks[i].mFit.mOffsetStart) {
                        if (playbacks[i].mFraction >= playbacks[i].mFit.mOffsetEnd)
                            share = 1.0f;
                    } else {
                        float begin = playbacks[i].mLastFraction > playbacks[i].mFit.mOffsetStart
                                          ? playbacks[i].mLastFraction
                                          : playbacks[i].mFit.mOffsetStart;
                        float end = playbacks[i].mFraction < playbacks[i].mFit.mOffsetEnd
                                        ? playbacks[i].mFraction
                                        : playbacks[i].mFit.mOffsetEnd;
                        share = (end - begin) /
                                (playbacks[i].mFit.mOffsetEnd - playbacks[i].mFit.mOffsetStart);
                    }
                    if (mirror) {
                        position.x += playbacks[i].mFit.mOffset.x * -share;
                        position.y += playbacks[i].mFit.mOffset.y * share;
                        position.z += playbacks[i].mFit.mOffset.z * -share;
                    } else {
                        AddTo(position, Scale(playbacks[i].mFit.mOffset, share));
                    }
                    SetBonePosition(pose, gAnimationProvider->GetHipsNodeIndex(), position);
                }
                PlaceHips(heading, heading, workPose, mContext->GetModelScale(), offset, mirrored);
            }
        }
        total += weight;
        if (part == kBody && settings) {
            if (i == 0)
                mPlayback.CopyFrom(settings);
            else if (i > 0)
                mPlayback.Combine(settings);
        }
        if (i > 0) {
            float share = 1.0f;
            if (total != 0.0f)
                share = weight / total;
            BlendPose(workPose, gWorkPoses[(work + 1) % 2], share, part);
        }
        ++work;
        work %= 2;
    }

    if (part == kFace) {
        if (gForceBindPoseFace || gForceBindPoseAll)
            mSkeleton->GetStillPose(workPose, 0);
        MEM_copy(&pose[gAnimationProvider->GetFirstFaceNodeIndex() * 12],
                 &workPose[gAnimationProvider->GetFirstFaceNodeIndex() * 12],
                 gAnimationProvider->GetFaceNodeCount() * 12 * sizeof(float));
    } else if (part == kHands) {
        // Each hand is copied with the other one's count of bones; both have eight.
        if (gForceBindPoseHands || gForceBindPoseAll)
            mSkeleton->GetStillPose(workPose, 0);
        MEM_copy(&pose[gAnimationProvider->GetRightThumbNodeIndex() * 12],
                 &workPose[gAnimationProvider->GetRightThumbNodeIndex() * 12],
                 gAnimationProvider->GetLeftFingerNodeCount() * 12 * sizeof(float));
        MEM_copy(&pose[gAnimationProvider->GetLeftThumbNodeIndex() * 12],
                 &workPose[gAnimationProvider->GetLeftThumbNodeIndex() * 12],
                 gAnimationProvider->GetRightFingerNodeCount() * 12 * sizeof(float));
    } else if (part == kBody) {
        if (flags & kMoving) {
            COORD4 rotation;
            GetBoneRotation(pose, gAnimationProvider->GetTrajectoryNodeIndex(), &rotation);
            float heading = QuaternionRoll(AsQuat(rotation));
            if (mirrored)
                heading = -heading;
            for (i = 0; i < count; ++i) {
                if (!playbacks[i].mAbsTrans)
                    playbacks[i].mPathHeading += heading - playbacks[i].mHeading;
                playbacks[i].mHeading = heading;
            }
            ReportHips(pose);
        }
        if (!lbl_806242A0) {
            CenterHips(pose, 1);
        } else {
            COORD3 position = gZeroCoord3;
            GetBonePosition(pose, gAnimationProvider->GetHipsNodeIndex(), &position);
            position.y = mContext->GetModelPosition().y;
            lbl_80695940 = position;
            CenterHips(pose, 1);
        }
    }
}

// An animation that is not loaded moves on too, as long as its length is known.
void cWarpObject::Advance(cWarpPlayback* playbacks, int count, int flags)
{
    if (!count)
        return;
    Slot* bank = (flags & kAlternateBank) ? mAlternateSlots : mSlots;
    int slots[cPlaybackList::kCapacity];
    LoadAnimations(flags, playbacks, count, slots);
    for (int i = 0; i < count; ++i) {
        int slot = slots[i];
        float duration = 0.0f;
        if (slot >= 0)
            duration = bank[slot].mDuration;
        else
            duration = mMissing.mDuration;
        playbacks[i].mLastFraction = playbacks[i].mFraction;
        cAnimInfo* info = playbacks[i].mInfo;
        if (duration > 0.0f)
            AdvanceFraction(info, &playbacks[i].mFraction, duration,
                            playbacks[i].mFrameTime);
    }
}

// Nothing in the game's poses moves the player this way.
cSceneObject cWarpObject::GetMovement(float)
{
    cSceneObject movement;
    movement.SetPosition(gZeroCoord3);
    movement.SetAngles(gZeroCoord3);
    return movement;
}

// The hips and the player's path are both turned; a mirrored player's hips are on the other side.
void cWarpObject::PlaceHips(float heading, float turn, float* pose, COORD3 scale, COORD3 offset,
                            int mirrored)
{
    offset.y = 0.0f;
    int hips = gAnimationProvider->GetHipsNodeIndex();
    int trajectory = gAnimationProvider->GetTrajectoryNodeIndex();
    COORD3 placed;
    COORD3 position;
    COORD4 rotation;
    COORD4 pathRotation;
    COORD4 turned;
    COORD4 hipsRotation;
    GetBoneRotation(pose, trajectory, &pathRotation);
    GetBoneRotation(pose, hips, &hipsRotation);
    GetBonePosition(pose, hips, &position);
    MakeHeadingTurn(&turned, heading);
    MultiplyTurns(hipsRotation, turned, &rotation);
    position.x *= scale.x;
    position.y *= scale.y;
    position.z *= scale.z;
    if (turn == heading) {
        TurnVector(turned, position, &placed);
    } else {
        float s = sinf(turn);
        float c = cosf(turn);
        placed.x = position.x * c + position.z * s;
        placed.y = position.y;
        placed.z = position.z * c - position.x * s;
    }
    if (mirrored)
        placed.x = -placed.x;
    AddTo(placed, offset);
    SetBoneRotation(pose, hips, rotation);
    SetBonePosition(pose, hips, placed);
    MultiplyTurns(pathRotation, turned, &rotation);
    SetBoneRotation(pose, trajectory, rotation);
}

// Without the player's path the hips move by what the animation moved them since the frame before,
// also when it starts over in between; start is its first frame and length how many follow.
void cWarpObject::EvalAnimation(EAGLAnim::FnAnim* animation, EAGLAnim::FnAnim* auxiliary,
                                float from, float to, float start, float length, float* pose,
                                int mask, int absTrans, int withHands)
{
    int hips = gAnimationProvider->GetHipsNodeIndex();
    if (!animation) {
        if (!mask)
            mSkeleton->GetStillPose(pose, 0);
        return;
    }
    if (!mask) {
        if (absTrans) {
            animation->EvalSQT(to, pose, 0);
        } else {
            animation->EvalSQT(from, pose, 0);
            if (to == from) {
                CenterHips(pose, 0);
            } else {
                COORD3 before;
                GetBonePosition(pose, hips, &before);
                if (to < from) {
                    COORD3 end;
                    COORD3 begin;
                    COORD3 after;
                    COORD3 moved;
                    float last = start + length;
                    animation->EvalSQT(last, pose, 0);
                    GetBonePosition(pose, hips, &end);
                    animation->EvalSQT(start, pose, 0);
                    GetBonePosition(pose, hips, &begin);
                    if (to > start) {
                        animation->EvalSQT(to, pose, 0);
                        GetBonePosition(pose, hips, &after);
                    } else {
                        after = begin;
                    }
                    moved.x = end.x - before.x + after.x - begin.x;
                    moved.y = after.y;
                    moved.z = end.z - before.z + after.z - begin.z;
                    SetBonePosition(pose, hips, moved);
                    return;
                }
                if (to > 0.0f) {
                    COORD3 after;
                    animation->EvalSQT(to, pose, 0);
                    GetBonePosition(pose, hips, &after);
                    after.x -= before.x;
                    after.z -= before.z;
                    SetBonePosition(pose, hips, after);
                }
            }
        }
    }
    if (auxiliary && withHands)
        auxiliary->EvalSQT(to, pose, 0);
}

// Animations run at their own rate, 60 frames a second when none is recorded.
void cWarpObject::AdvanceFraction(cAnimInfo* info, float* fraction, float duration, float time)
{
    const cAnimPlaybackSettings* settings = 0;
    if (info)
        settings = info->GetPlayback();
    float frames = duration - 1.0f;
    float frame = *fraction * frames;
    float rate = 0.0f;
    float speed = 1.0f;
    if (settings) {
        rate = settings->mDataRate;
        speed = 1.0f;
    }
    if (rate <= 0.0f)
        rate = 60.0f;
    if (speed <= 0.0f)
        speed = 1.0f;
    float step = time * rate * speed;
    frame += step;
    *fraction = frame / frames;
}

// The result replaces the first pose.
void cWarpObject::BlendPose(float* pose, const float* other, float weight, int mask)
{
    EAGLAnim::FnPoseBlender::Blend(mBoneCount, weight, other, pose, pose, &lbl_80699B14[mask]);
}

// The height goes to the player on its own first, then with the player's own height in its place.
void cWarpObject::ReportHips(float* pose)
{
    COORD3 position;
    GetBonePosition(pose, gAnimationProvider->GetHipsNodeIndex(), &position);
    mContext->SetHipsHeight(position.y);
    position.y = mContext->GetModelPosition().y;
    mContext->SetChooserPosition(position);
}

// Asks for the node in the world, from the pose being made.
int cWarpObject::GetNode(int node, COORD3* position, MATRIX3* rotation, COORD4* quat)
{
    return GetNode(node, position, rotation, quat, kPlaced | kWorkPose);
}

// The rotation comes as a quaternion if one is asked for, else as a matrix.
int cWarpObject::GetNode(int node, COORD3* position, MATRIX3* rotation, COORD4* quat, int flags)
{
    EAGL::Transform transform;
    GetNodeTransform(node, &transform, flags);
    if (!quat) {
        MATRIX3 unusedRotation;
        COORD3 unusedPosition;
        transform.ExtractRotTrans(rotation ? rotation : &unusedRotation,
                                  position ? position : &unusedPosition);
    } else {
        COORD4 translation;
        transform.ExtractQuatTrans(quat, &translation);
        if (position)
            *position = *(COORD3*)&translation;
    }
    return 1;
}

// A player that is mirrored, or left-handed in a right-handed animation, has the x axis turned.
void cWarpObject::GetNodeTransform(int node, EAGL::Transform* transform, int flags)
{
    cChooseContext* context = mContext;
    EAGL::Transform* nodes = EAGLAnimationBuffer;
    int mirrored;
    if (flags & kWorkPose) {
        mSkeleton->PoseSQTToGlobal(mPose, nodes, 0);
        mirrored = context->IsMirrored();
    } else {
        mirrored = context->IsShownMirrored();
        mSkeleton->PoseSQTToGlobal(mShownPose, nodes, 0);
    }
    if (flags & kPlaced) {
        if (flags & kWorkPose) {
            COORD3 position = gZeroCoord3;
            COORD3 scale = context->GetModelScale();
            if (!lbl_806242A0) {
                position = context->GetModelPosition();
                transform->BuildSRT(scale.x, scale.y, scale.z, 0.0f, 0.0f, 0.0f, position.x,
                                    position.y, position.z);
            } else {
                position = lbl_80695940;
                transform->BuildSRT(scale.x, scale.y, scale.z, 0.0f, 0.0f, 0.0f, position.x,
                                    position.y, position.z);
            }
        } else {
            *transform = *context->GetPoseTransform();
        }
    } else {
        COORD3 scale = context->GetModelScale();
        transform->BuildScale(scale.x, scale.y, scale.z, 1.0f);
    }
    if (mirrored)
        transform->PrependScale(-1.0f, 1.0f, 1.0f, 1.0f);
    transform->PreMult(nodes[node]);
}

// Both sets of slots are empty afterwards.
void cWarpObject::ReleaseAll()
{
    for (int i = 0; i < kSlotCount; ++i) {
        if (mSlots[i].mAnimation)
            gAnimationProvider->ReleaseAnimationResource(mSlots[i].mKey, mSlots[i].mAnimation,
                                                   mSlots[i].mAuxiliary);
        if (mAlternateSlots[i].mAnimation)
            gAnimationProvider->ReleaseAnimationResource(mAlternateSlots[i].mKey,
                                                   mAlternateSlots[i].mAnimation,
                                                   mAlternateSlots[i].mAuxiliary);
        mSlots[i].mKey = 0;
        mSlots[i].mAnimation = 0;
        mSlots[i].mAuxiliary = 0;
        mAlternateSlots[i].mKey = 0;
        mAlternateSlots[i].mAnimation = 0;
        mAlternateSlots[i].mAuxiliary = 0;
    }
}

// Only the height stays, in units of the player's own size if unscale is set.
void cWarpObject::CenterHips(float* pose, int unscale)
{
    COORD3 position;
    int hips = gAnimationProvider->GetHipsNodeIndex();
    GetBonePosition(pose, hips, &position);
    position.x = 0.0f;
    position.z = 0.0f;
    if (unscale)
        position.y /= mContext->GetModelScale().y;
    SetBonePosition(pose, hips, position);
}

// The hands' bones come from the auxiliary animation, so it is only read when one of them is asked
// for. The turn of the hips is that of the player's path.
int cWarpObject::SampleNodes(unsigned int animName, int count, int* nodes, float time, int mirrored,
                             COORD3* positions, COORD4* quats, float* unused, MATRIX3* rotations,
                             float* length, float step, int times)
{
    cAnimationProvider* provider = gAnimationProvider;
    int record = provider->GetChooserRecordIndex();
    int hips = gAnimationProvider->GetHipsNodeIndex();
    int trajectory = gAnimationProvider->GetTrajectoryNodeIndex();
    EAGLAnim::FnAnim* animation;
    EAGLAnim::FnAnim* auxiliary;
    float duration;
    if (nodes[0] == -1)
        return 0;
    provider->AcquireAnimationResource(animName, &duration, &animation, &auxiliary);
    if (!animation)
        return 0;
    if (length)
        *length = duration;
    if (time < 0.0f)
        time = duration;
    if (unused || positions || quats || rotations) {
        int i;
        int needsAuxiliary = 0;
        for (i = 0; i < count && !needsAuxiliary; ++i) {
            if (nodes[i] != hips && nodes[i] != record && nodes[i] != trajectory)
                needsAuxiliary = 1;
        }
        EAGL::Transform* transforms = EAGLAnimationBuffer;
        for (int t = 0; t < times; ++t) {
            animation->EvalSQT(time, gWorkPoses[0], 0);
            if (needsAuxiliary)
                auxiliary->EvalSQT(time, gWorkPoses[0], 0);
            if (mirrored)
                mSkeleton->MirrorPose(0, trajectory, gWorkPoses[0], gWorkPoses[0], true);
            mSkeleton->PoseSQTToGlobal(gWorkPoses[0], transforms, 0);
            for (i = 0; i < count; ++i) {
                int node = nodes[i];
                if (node == record)
                    node = hips;
                if (!rotations) {
                    if (quats || positions) {
                        COORD4 quat;
                        COORD4 translation;
                        transforms[node].ExtractQuatTrans(&quat, &translation);
                        if (positions) {
                            positions->x = translation.x;
                            positions->y = translation.y;
                            positions->z = translation.z;
                            ++positions;
                        }
                        if (node == hips)
                            transforms[trajectory].ExtractQuatTrans(&quat, &translation);
                        if (quats)
                            *quats++ = quat;
                    }
                } else {
                    COORD3 translation;
                    transforms[node].ExtractRotTrans(rotations, &translation);
                    if (positions)
                        *positions++ = translation;
                    if (node == hips)
                        transforms[trajectory].ExtractRotTrans(rotations, &translation);
                    ++rotations;
                }
            }
            time += step;
        }
    }
    provider->ReleaseAnimationResource(animName, animation, auxiliary);
    return 1;
}

// Splits the turn from one direction to another between the eyes and the neck; the head gets the
// same turn as the neck. The eyes go first and give their part back as the head follows. Nobody
// turns by more than a quarter circle.
float SplitTurn(int gradual, float weight, const COORD3& from, const COORD3& to, COORD4* eyesTurn,
                COORD4* neckTurn)
{
    float cosine = DotProduct(from, to);
    float angle;
    float share = gCurveInterpolator->Interpolate(0.0f, 1.0f, 0.0f, 0.0f, weight);
    if (cosine >= 0.999f) {
        angle = 0.0f; // Not used on this path.
        eyesTurn->x = eyesTurn->y = eyesTurn->z = 0.0f;
        neckTurn->x = neckTurn->y = neckTurn->z = 0.0f;
        eyesTurn->w = neckTurn->w = 1.0f;
    } else {
        angle = acosf(cosine);
        if (angle > 3.14159265f / 2.0f)
            angle = 3.14159265f / 2.0f;
        float rest;
        if (weight < 0.5f)
            rest = gCurveInterpolator->Interpolate(0.0f, 1.0f, 0.0f, 0.0f, weight * 2.0f) - share * 0.8f;
        else
            rest = 1.0f - share * 0.8f;
        float eyesAngle = angle * rest;
        angle *= 0.4f;
        if (gradual)
            angle *= share;
        COORD3 axis = CrossProduct(from, to);
        MakeAxisTurn(axis, angle, neckTurn);
        MakeAxisTurn(axis, eyesAngle, eyesTurn);
    }
    return share;
}

// Works in the space of a head that looks straight ahead. While the head turns from one place to
// the next, both turns are put together; else the head and neck go from where the animation has
// them to the new turn.
void cWarpObject::LookAt(float weight, const COORD3& target, int hasLast, COORD3* lastTarget)
{
    int neck = gAnimationProvider->GetNeckNodeIndex();
    int head = gAnimationProvider->GetHeadNodeIndex();
    COORD4 neckTurn;
    COORD4 headTurn;
    COORD4 eyeTurn;
    COORD3 look;
    EAGL::Transform inverse;
    EAGL::Transform transform;
    GetBoneRotation(mShownPose, neck, &eyeTurn);
    look = QuaternionToAngles(AsQuat(eyeTurn)); // Replaced below before it is used.
    COORD4 eyes; // Worked out in each case, but the eyes of the pose are not turned.
    COORD3 ahead;
    COORD4 newHead;
    COORD4 newNeck;
    COORD4 eyesPart;
    GetBoneRotation(mShownPose, neck, &neckTurn);
    SetBoneRotation(mShownPose, neck, gZeroCoord4);
    GetBoneRotation(mShownPose, head, &headTurn);
    SetBoneRotation(mShownPose, head, gZeroCoord4);
    GetNodeTransform(head, &transform, kPlaced);
    transform.Inverse(inverse);
    inverse.TransformPoint(target, look);
    if (look.x < 0.0f)
        look.x = 0.0f;
    look = Normalize(look);

    ahead.y = 1.0f;
    ahead.x = ahead.z = 0.0f;
    if (hasLast) {
        COORD4 lastEyesPart;
        COORD4 lastNeckPart;
        COORD4 nextNeckPart;
        COORD4 nextEyesPart;
        COORD3 last;
        inverse.TransformPoint(*lastTarget, last);
        last = Normalize(last);
        SplitTurn(0, 1.0f, ahead, last, &lastEyesPart, &lastNeckPart);
        SplitTurn(1, weight, last, look, &nextEyesPart, &nextNeckPart);
        MultiplyTurns(lastNeckPart, nextNeckPart, &newHead);
        newNeck = newHead;
        MultiplyTurns(sLeftEyeTurn, lastEyesPart, &eyesPart);
        MultiplyTurns(eyesPart, nextEyesPart, &eyes);
    } else {
        COORD4 neckPart;
        float share = SplitTurn(1, weight, ahead, look, &eyesPart, &neckPart);
        if (weight < 1.0) {
            BlendTurns(headTurn, neckPart, share, &newHead);
            BlendTurns(neckTurn, neckPart, share, &newNeck);
            MultiplyTurns(eyeTurn, eyesPart, &eyes);
        } else {
            newHead = neckPart;
            newNeck = neckPart;
            MultiplyTurns(sLeftEyeTurn, eyesPart, &eyes);
        }
    }
    SetBoneRotation(mShownPose, head, newHead);
    SetBoneRotation(mShownPose, neck, newNeck);
}

// The base event supplies no receiver for a position or rotation.
cAnimationTransformEvent* cAnimationEvent::GetTransformEvent()
{
    return 0;
}

// Concrete events can expose their settings for tuning.
void cAnimationEvent::Register()
{
}

// Animation events supply a nonzero value for the inherited tuning hook.
int cAnimationEvent::IsSelectable()
{
    return 1;
}

// A base chooser does not make this alternate selection.
int cChooser::ChooseForEvent(cChoice*, cChooseContext*, int)
{
    return 0;
}

// Uses the chooser's own selection test.
int cChooser::ChooseAgain(cChoice* choice, cChooseContext* context)
{
    return UpdateChoice(choice, context);
}

// The base chooser has no enumerated animations.
int cChooser::GetAssetCount()
{
    return 0;
}

// The base chooser cannot supply an animation by index.
cAnimAsset* cChooser::GetAssetAt(int)
{
    return 0;
}

// Supplies the class ID used by the tuning registry.
unsigned int cConnection::GetTypeId()
{
    return lbl_8069595C;
}

// Supplies the fixed destination for this connection.
unsigned int cConnection::GetDestination(unsigned int, cChooseContext*)
{
    return mDestination;
}

// Checks for a keyed list or a default name.
inline int HasAnimationNames(const cAnimPairList& transitions)
{
    return transitions.mMap || transitions.mDefaultName;
}

// Checks for a keyed list or a default transition name.
int cConnection::HasTransitionNames()
{
    return HasAnimationNames(mTransitions);
}

// Supplies the class ID used by the tuning registry.
unsigned int cConduit::GetTypeId()
{
    return lbl_80695960;
}

// Checks for a keyed list or a default transition name.
int cConduit::HasTransitionNames()
{
    return HasAnimationNames(mTransitions);
}

// Supplies the class ID used by the tuning registry.
unsigned int cTransition::GetTypeId()
{
    return lbl_80695964;
}

// Uses the class hash installed by animation library initialization.
unsigned int cAnimation::GetTypeId()
{
    return lbl_80695968;
}

// Uses the class hash installed by animation library initialization.
unsigned int cState::GetTypeId()
{
    return lbl_80699B0C;
}

// Uses the class hash installed by animation library initialization.
unsigned int cSubContainer::GetTypeId()
{
    return lbl_80699B10;
}
