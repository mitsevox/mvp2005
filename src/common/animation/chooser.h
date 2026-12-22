// chooser.h: cChooser, the base of the tuning records that pick an animation for a player
// (cRandom, cLinearChooser, cPitchChooser and the other "cXxxChooser" records), and the classes
// a choice reads. The base's own code is in the animation library
// (gamelib/animlib/Unk8037B3AC.cpp), and every name here is ours (evidence.tsv).
#ifndef CHOOSER_H
#define CHOOSER_H

#include "common/animation/randomgenerator.h"
#include "gamelib/tunables.h"
#include "common/parsable.h"
#include "common/ai/scenes/scene.h"
#include "common/ai/player/player.h"
#include <math.h>

inline float cTPScene::RandomFloat(float top, const char* file, int line) {
    return mRandom->Random(1000000, file, line) * top * 0.000001f;
}

inline int cTPScene::Random(int range, const char* file, int line)
{
    return mRandom->Random(range, file, line);
}

class cAnimation;
class cSubContainer;

class cAnimAsset;

class cAnimInfo;
struct cChoice;
class cState;
struct cWarpPlayback;

// Which of a chooser's ways of choosing an animation asks for.
enum eChooseMode {
    kChooseFirst = 0,
    kChooseAgain = 1,
    kChooseUpdate = 3
};

// What the animation graph's state records and the animations a list names have in common.
class cAnimRecord : public cTunables {
public:
    cAnimRecord(unsigned int typeId) : cTunables(typeId) {}
    // Uses the shared tuning-record cleanup.
    virtual ~cAnimRecord() {}

    // The record itself, for the callers that know which kind it is.
    virtual cState* GetState() { return (cState*)this; }
    virtual cAnimAsset* GetAsset() { return (cAnimAsset*)this; }
    virtual int IsState() { return 0; }
    virtual int IsAsset() { return 0; }
    // Fills *choice with what to play; returns whether it could. Only a container has a choice.
    virtual int Choose(cChoice* choice, cChooseContext* context, int mode, int b, int c, int d);
};

// An animation a weight list names: a cAnimation or cSubContainer record, found by name.
// In progress: virtual slots 17 and 19..21 are unknown.
class cAnimAsset : public cAnimRecord {
public:
    cAnimAsset(unsigned int typeId) : cAnimRecord(typeId) {}

    virtual int IsAsset() { return 1; }
    virtual int Choose(cChoice* choice, cChooseContext* context, int mode, int b, int c, int d);
    // Describes the animation for the pose in up to capacity records; returns how many it filled.
    virtual int Describe(cWarpPlayback* playback, int capacity) { return 0; }
    virtual cAnimAsset* AssetSlot17() { return 0; }
    // The record itself when it is a cAnimation, else 0.
    virtual cAnimation* GetAnimation() { return 0; }
    virtual cAnimAsset* AssetSlot19() { return 0; }
    virtual cAnimAsset* AssetSlot20() { return 0; }
    virtual cAnimAsset* AssetSlot21() { return 0; }
    // The record itself when it is a cSubContainer, else 0.
    virtual cSubContainer* GetSubContainer() { return 0; }

    // The cAnimation record with this name hash, else the cSubContainer one (0x80383334).
    static cAnimAsset* Find(unsigned int nameHash);
};

// How a choice bends its animation so that it fits: moved over by an offset, turned, or played
// faster, each during its own part of the animation (0 to 1).
struct cChoiceFit {
    cChoiceFit() {
        mHasOffset = 0;
        mHasTurn = 0;
        mHasRate = 0;
    }

    int mHasOffset;                 // 0x00
    int mHasTurn;                   // 0x04
    int mHasRate;                   // 0x08
    COORD3 mOffset;                 // 0x0C in inches
    float mOffsetStart;             // 0x18
    float mOffsetEnd;               // 0x1C
    float mTurn;                    // 0x20 in radians
    float mTurnStart;               // 0x24
    float mTurnEnd;                 // 0x28
    float mRate;                    // 0x2C the speed is multiplied by it
    float mRateStart;               // 0x30
    float mRateEnd;                 // 0x34
};

// The result of a choice: the animations to play together and how much of each.
struct cChoice {
    cChoice() : mAssetCount(0) {}

    int mAssetCount : 4;            // 0x00 how many of the animations are used, 0 for none
    cAnimAsset* mAssets[4];         // 0x04
    float mWeights[4];              // 0x14 each animation's share; together they make 1
    cChoiceFit mFit;                // 0x24
};

inline int cAnimRecord::Choose(cChoice* choice, cChooseContext*, int, int, int, int)
{
    choice->mAssetCount = 0;
    return 1;
}

inline int cAnimAsset::Choose(cChoice* choice, cChooseContext*, int, int, int, int)
{
    choice->mAssetCount = 0;
    return 1;
}

// A tuning record that picks an animation. In progress: slots 12..16 are named by number; 12 to
// 14 choose again with a set first number, 15 and 16 count and index a chooser's animations.
class cChooser : public cTunables {
public:
    cChooser(unsigned int typeId) : cTunables(typeId) {}
    cChooser(const char* name) : cTunables(name) {}


    // Choose(choice, context, 0, b, c, 0) (0x80382D70).
    virtual int Choose(cChoice* choice, cChooseContext* context, int b, int c);
    // 0 in the base (0x8038B860); cEventChooser chooses again with 2 and d.
    virtual int ChooserSlot12(cChoice* choice, cChooseContext* context, int d);
    virtual int ChooserSlot13(cChoice* choice, cChooseContext* context) = 0;
    // Slot 13's answer in the base (0x8038B868).
    virtual int ChooserSlot14(cChoice* choice, cChooseContext* context);
    // 0 in the base (0x8038B89C); cHandChooser's number of listed animations.
    virtual int ChooserSlot15();
    // 0 in the base (0x8038B8A4); cHandChooser's animation at index.
    virtual cAnimAsset* ChooserSlot16(int index);
    // Picks an animation for the context's player into *choice; returns Finish's answer.
    virtual int Choose(cChoice* choice, cChooseContext* context, int a, int b, int c, int d) = 0;

protected:
    // The shared end of every Choose (0x80382DB4); returns what the chooser it hands on to returns.
    int Finish(cChoice* choice, cChooseContext* context, int a, int b, int c, int d);
};

class cAnimationConnection;
class cAnimationEvent;
class cAnimationEventList;
class cAnimationWarp;
class cTransition;
class cWarpObject;

// One animation being played, as the pose reads it.
struct cWarpPlayback {
    unsigned int mAnimName;         // 0x00 the hash of the animation's name
    cAnimInfo* mInfo;               // 0x04
    int mAbsTrans;                  // 0x08 the state's setting of that name
    int mStarted;                   // 0x0C zero for the first frame
    float mFraction;                // 0x10 how far into the animation, 0 to 1
    float mLastFraction;            // 0x14 the same a frame ago
    float mFrameTime;               // 0x18 the time the frame takes, in seconds
    float mWeight;                  // 0x1C its share of the pose
    float mMoveWeight;              // 0x20 its share of the player's movement
    cAnimationEventList* mEvents;   // 0x24 what happens during the animation
    cChoiceFit mFit;                // 0x28
    float mHeading;                 // 0x60 in radians
    float mPathHeading;             // 0x64 the heading the animation has by itself, or with
                                    //      mAbsTrans what is added to it
};

// The animations that make up a pose.
struct cPlaybackList {
    enum { kCapacity = 8 };

    int mCount;
    cWarpPlayback mEntries[kCapacity];
};

// The change from one animation to the next: a curve with a slope at both ends.
struct cSlotBlend {
    cSlotBlend() { Clear(); }

    void Clear() {
        mFrom = 0.0f;
        mTo = 0.0f;
        mFromSlope = 0.0f;
        mToSlope = 0.0f;
        mDuration = 0.0f;
    }

    float mFrom;                    // 0x00
    float mTo;                      // 0x04
    float mFromSlope;               // 0x08
    float mToSlope;                 // 0x0C
    float mDuration;                // 0x10 in seconds
    float mElapsed;                 // 0x14 in seconds
};

class cAnimationState;

// Plays the animation states of a player: picks an animation for each state, blends from one to
// the next and hands the result to the pose. In progress: its original name is unknown.
class cAnimationNode : public cLibNode {
public:
    cAnimationNode(cWarpObject* pose, int bodyPart, cTPScene* scene, cChooseContext* context);
    virtual ~cAnimationNode() {}
    // Starts the transition that waits for this event of the animation, then tells the context.
    virtual void HandleEvent(int event, void* payload, int value);

    // One of the three animations the node keeps while it blends from one to the next.
    struct Slot {
        enum { kWarpCount = 3 };

        // An empty slot also lets go of the fit of its choice.
        void SetInUse(int inUse);
        int GetInUse() const { return mInUse; }

        unsigned int mKindId;   // 0x00 the kind of the animation
        float mTime;            // 0x04 how far into the animation, 0 to 1
        cChoice mChoice;        // 0x08
        cChooser* mChooser;     // 0x64 what picked the choice
        cAnimationWarp* mWarps[kWarpCount]; // 0x68 the state's warps, 0 for none
        float mPathHeading;     // 0x74 the playback's, kept between frames
        signed char mWarpCount; // 0x78
        int mAbsTrans;          // 0x7C the state's setting of that name
        int mStarted;           // 0x80 zero until the first frame has played
        int mInUse;             // 0x84 zero for an empty slot
    };

    // What StartState puts back when the new state has no animation to play.
    struct SavedState {
        cAnimationConnection* mStateConnection; // 0x00
        cAnimationConnection* mConnection;      // 0x04
        cTransition* mTransition;               // 0x08
        unsigned int mUnk83C;                   // 0x0C
        signed char mSlot;                      // 0x10
        int mActive;                            // 0x14
        int mTransitionDue;                     // 0x18
        int mInUse[3];                          // 0x1C
        int mHasOffset;                         // 0x28 the current choice's fit
        int mHasTurn;                           // 0x2C
        int mHasRate;                           // 0x30
        Slot mNextSlot;                         // 0x34
    };

    // Whether any animation is playing, so that there is a pose to show.
    bool IsPlaying() const { return mSavedPlaybacks.mCount != 0; }
    // How the current animation is being played.
    cChoice GetPlayback() { return mSlots[mSlot].mChoice; }

    // How many animations can move the player at once, and how many events a frame can reach.
    enum { kMovingCapacity = 4, kFoundCapacity = 10 };

    void Reset();
    void Update(int flags);
    void SetActive(int active);
    // Whether the pose's second set of animations is in use. Turning it off gives them back.
    void SetPosing(int posing);
    // Gives back every animation that the pose holds, in both of its sets.
    void ReleaseAnimations();
    // Advances the blend and gives the share of the previous and the current animation.
    void UpdateBlend(float* weights);
    // Writes a line of text for each animation being played; returns how many.
    int ListPlaybacks(char** lines, int capacity);
    void FinishPose(int flags);
    void ShowSavedPose();
    void SavePlaybacks(unsigned int** stream);
    void LoadPlaybacks(const unsigned int** stream, cPlaybackList* list);
    void BlendPlaybacks(int fromCount, int toCount, const unsigned int** from,
                        const unsigned int** to, float weight);
    void ClearSlots();
    // Works out where a node of the skeleton will be when the current animation has played on for a
    // time in seconds, or has played this long since the start of an event.
    int GetNodeAtTime(int node, unsigned int event, COORD3* position, MATRIX3* rotation, float time,
                      float rate);
    // How long until the playing animations reach an event, in seconds; -1 if one of them has no
    // such event. A change of speed that is to come counts unless ignoreRate is set.
    float GetTimeToEvent(unsigned int event, int ignoreRate);
    // Lists the events that the animations reach between two moments, from 0 to 1. Returns
    // whether one of them needs a place.
    int FindEvents(float from, float to, const float* lengths, const float* weights,
                   cAnimInfo** infos, int count, int* last, int* found, int unk, int* foundCount,
                   int includeEnd);
    int UpdateEvents(cWarpPlayback* playbacks, int count, int* last, int* found, int capacity,
                     int* foundCount);
    // What PlayAhead is asked for.
    enum {
        kOwnSpace = 1,   // places in the player's own space, not the field's
        kMoveState = 2,  // moves *state to where the player ends up
        kEventEnd = 4,   // plays to the end of the event, not to its start
        kElseEnd = 8,    // plays to the end of the animation if the event has passed
        kAdjust = 0x10,  // counts the warps of the animations and the fit of their choices
        kLimitTime = 0x20 // stops when *time, in seconds, is up
    };
    // What PlayAhead answers.
    enum {
        kReached = 0x10000, // the player got there
        kReachedByCut = kReached + 1, // a step had no connection, so the next state just starts
        kReachedTimeUp = kReached + 2, // the time was up first
        kPassed = 1,        // the event had already passed
        kNoEvent = 2,       // the animation has no such event
        kNothingToPlay = 3
    };
    // Works out when and where playing on from *state, in this animation, reaches an event.
    int PlayAhead(cAnimationState* state, unsigned int animation, unsigned int event, float* time,
                  int flags);
    // Also gives where the player then is, how it is turned and the event that was found.
    int PlayAhead(cAnimationState* state, unsigned int animation, unsigned int event, float* time,
                  COORD3* position, COORD3* angles, cAnimationEvent** foundEvent, int flags);
    // The same for count of the skeleton's nodes.
    int PlayAhead(cAnimationState* state, unsigned int animation, unsigned int event, float* time,
                  int count, int* nodes, COORD3* positions, COORD3* angles,
                  cAnimationEvent** foundEvent, int flags);
    // What PlayAhead does for each animation it goes through.
    void MoveAhead(cAnimation* animation, int* first, float from, float to, int count, int* nodes,
                   float* heading, COORD3* position, MATRIX4* placement, COORD3* positions,
                   float* angles);
    // Picks an animation for a state and puts it in a slot; returns whether there was one.
    int LoadSlot(unsigned int state, Slot* slot, cChooseContext* context, int b, int c);
    int LoadNextSlot(unsigned int state);
    void StartSlot(float offset, unsigned int state, int mode, unsigned int fromEvent,
                   unsigned int toEvent);
    void Save(SavedState* saved);
    void Restore(const SavedState* saved);
    // Goes to a state at once, blending over this many frames; 0 stops playing. While locked, only
    // the same state may be asked for again.
    bool StartState(float frames, unsigned int state, int lock);
    void FindSlotConnection();
    // Plays the current state again when its animation ends.
    void RepeatState();
    int GoToState(cAnimationConnection* connection);
    // The connection from a state to another, or 0.
    cAnimationConnection* FindStateConnection(cState* from, unsigned int to);
    // Asks for a state, to follow the current one when its transition comes. Returns whether it
    // can.
    bool SetState(unsigned int state, bool lock, unsigned int connection);
    void StartTransition(cTransition* transition);
    cState* FindState(unsigned int state);
    int GetPlaybackCount();
    // Whether one of the animations moves the player to an absolute place.
    int HasAbsoluteTranslation();
    // Notes how old the slot being worked on is: 0 the current one, 1 the oldest, 2 the previous.
    void SetSlotAge(int slot);

    // Current heading in radians for chooser comparisons.
    float GetHeading();
    void SetHeading(float heading);
    // Records an animation selection code when one was supplied.
    void SetAnimationCode(int code);
    // The previous animation slot's kind, or 0 for an empty slot.
    unsigned int GetPreviousAnimationKind();
    // How far one of the last three animations has played, 0 to 1: entry 0 is the current one,
    // 1 the oldest and 2 the previous. -1 for an empty entry.
    float GetAnimationTime(int entry);

    cWarpObject* mPose;         // 0x00C the player's body
    Slot mSlots[3];             // 0x010 the current animation and the ones it blends from
    cPlaybackList mPlaybacks;   // 0x1A8 what is being played this frame
    cPlaybackList mSavedPlaybacks; // 0x4EC the same read back from a replay
    int mAnimationCode;         // 0x830 code used when there is no chooser target
    cState* mState;             // 0x834 the state being played
    unsigned int mKindId;       // 0x838 its name hash, compared with batter kind IDs
    unsigned int mUnk83C;       // 0x83C the state asked for last
    unsigned int mLockedState;  // 0x840 the only state that may be asked for, or 0
    cAnimationConnection* mStateConnection; // 0x844 from the state to the next one
    cAnimationConnection* mConnection;      // 0x848 the same for its animation
    cTransition* mTransition;   // 0x84C how to blend to the next state
    int mTransitionDue;         // 0x850 whether the next frame starts the transition
    int mActive;                // 0x854 whether a state is being played
    int mPosing;                // 0x858 see SetPosing
    int mUnk85C;                // 0x85C cleared before each update; 0 while there is no pose to ask
    signed char mPlaybackIndex; // 0x860 the current animation's place in mPlaybacks, -1 for none
    signed char mSlot;          // 0x861 the slot of the current animation
    signed char mBodyPart;      // 0x862 what the node poses: cWarpObject::kBody, kFace or kHands
    int mEventIndex;            // 0x864 the last event of the animation that was reached
    cSlotBlend mBlend;          // 0x868
    cTPScene* mScene;           // 0x880
    cChooseContext* mContext;   // 0x884 what the choosers ask about the player
    float mHeading;             // 0x888 heading in radians
    int mSlotAge;               // 0x88C see SetSlotAge, -1 between slots
};

// Where a player stands and which animation they are in, for working out an animation before it
// plays. mFlags says which parts were given; the player's own values serve for the others.
// In progress: 0xA4..0xBB are unknown.
class cAnimationState {
public:
    // The parts given (mFlags).
    enum {
        kHasTransform = 1,
        kHasTime = 2,
        kHasChoice = 4,
        kHasKind = 8,
        kHasWarps = 0x20,
        kHasAll = 0x2F
    };

    cAnimationState() : mKindId(0), mFlags(0) {}

    COORD3 GetPosition();
    void SetPosition(const COORD3& position);
    // The way it faces in radians: -atan2(z, x) of the first row.
    float GetHeading();
    void SetHeading(float heading);

    EAGL::Transform mTransform; // 0x00
    float mTime;                // 0x40 how far into the animation, in seconds
    cChoice mChoice;            // 0x44 the animations being played
    unsigned int mKindId;       // 0xA0 the animation's name hash
    COORD3 mPositionA4;         // 0xA4 a copy of the player's 0x93C
    cAnimationWarp* mWarps[3];  // 0xB0 the warps of the animation, 0 for none
    int mFlags;                 // 0xBC
};

// A stage of a player's planned movement: where they will be and how they will be moving.
class cChooseTarget : public cAnimationState {
public:
    // At the origin, standing still.
    cChooseTarget();
    // As the player is now.
    cChooseTarget(cPlayer* player);

    void Set(cPlayer* player);
    void Set(cChooseTarget* other);

    COORD3 GetPoint() {
        COORD3 point = GetPosition();
        return point;
    }
    float GetAngle() {
        float angle = GetHeading();
        return angle;
    }

    // Whether the plan got to its end, and at what time in seconds (-1 when it did not).
    int GetTime(float* time) {
        int done = mUnkD8;
        *time = done ? mPlanTime : -1.0f;
        return done;
    }

    // The placement and heading, marked as given.
    void PlaceAs(cSceneObject* object);
    void PlaceAt(COORD3 position);
    void Face(float heading);
    void SetSpeed(float speed) { mSpeed = speed; }
    void SetAnimationCode(int code) { mAnimationCode = code; }
    void SetPlanTime(float time) { mPlanTime = time; }
    void AddPlanTime(float time) { mPlanTime += time; }
    // Ends the plan at a time.
    void EndAt(float time) {
        mUnkD8 = 1;
        mPlanTime = time;
    }
    void SetKind(unsigned int kind) {
        mKindId = kind;
        mFlags |= kHasKind;
    }

    char mPadC0[0xC];         // 0xC0 through 0xCB unknown
    int mAnimationCode;       // 0xCC code used when this target is supplied
    float mSpeed;             // 0xD0 in inches a second
    float mPlanTime;          // 0xD4 how many seconds ahead of now the plan is
    int mUnkD8;               // 0xD8 whether the goal planned last got to its end
};

// The heading a choice turns to: the target's when it has one, else the player's own (0x8026D504).
float GetTargetHeading(cPlayer* player, cChooseTarget* target);

// Whether the player's current animation kind is 0x94C34DBD.
int IsBatterAnimationKind(cPlayer* player);

// The animation code of a supplied target, or the player's when there is no target.
int GetAnimationCode(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode4(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode5(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode6(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode7(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode8(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode10(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode11(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode12(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode13(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode14(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode15(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode16(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode17(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode20(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode24(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode27(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode28(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode29(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode30(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode32(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode33(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode34(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode20To27(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode13To15(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode28Or29(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode30Or31(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode22Or25(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode22Or25Alternate(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode23Or26(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode3_4_7Or16(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode9Or11(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode16To19(cPlayer* player, cChooseTarget* target);
bool IsAnimationCode14Or19(cPlayer* player, cChooseTarget* target);
bool Unk8026DB3C(cPlayer* player, cChooseTarget* target);
bool Unk8026DC5C(cPlayer* player, cChooseTarget* target);

// Which side of a base a point is on, and the base a player stands by (choicehelpers.cpp).
int IsNearerPreviousBase(int base, const COORD3* point);
int FindBaseWithRunner(cPlayer* player, cPlayer* runner, int* base, int* previousSide,
                       float* distanceSquared);
bool IsClearOfBase(int base, const COORD3* point, int previousSide, COORD3* corner);

// The eighth of a circle a controller's stick points to, 0 to 7.
int GetRightStickOctant(int slot, int relative);
int GetLeftStickOctant(int slot, int relative);
// Where a base is on the field: 0 to 2 for first to third, anything else for home plate.
COORD3 GetBasePosition(int base);

// The flat direction of a heading (radians), with y up.
static inline COORD3 HeadingDirection(float heading) {
    COORD3 v;
    v.x = sinf(heading);
    v.y = 0.0f;
    v.z = cosf(heading);
    return v;
}

inline void cMovementRequest::StoreHeading(float heading) {
    mDirection = HeadingDirection(heading);
    mHasDirection = 1;
}

// The angle from b to a, in radians, brought into -pi to pi.
static inline float AngleBetween(float a, float b) {
    float d = a - b;
    d -= (float)floor(d * 0.15915494f + 0.5f) * 6.2831855f;
    return d;
}

// Animations listed by key (an event id, the hash of a hand's name), read from text. Library
// code in the animlib split (0x80384F28..0x803853F8). The tokenizer and cleanup remain in the
// original object.
class cHashTable;
class cAnimPairList : public cParsable {
public:
    cAnimPairList();
    // Text is NUL-terminated. Parse temporarily replaces the first '#' if present,
    // so that character must be writable.
    virtual void Parse(const char* text, int size);
    virtual ~cAnimPairList();

    // Finds the records the entries and the default name among the records of the class
    // typeName ("cAnimation", "cSubContainer"); names not found keep what they had.
    void Resolve(const char* typeName);
    // The offset-th animation listed under key, else the default.
    cAnimAsset* Get(unsigned int key, int offset);
    // Copies the records under this key, limited by a nonzero capacity.
    int Collect(unsigned int key, cTunables** records, int capacity);
    // Copies a separate list's mapping and default.
    void CopyFrom(const cAnimPairList& input);
    // The offset-th unresolved name under key, else the default name hash.
    unsigned int GetNameHash(unsigned int key, int offset);
    // The number of entries; 0 with no map.
    int Count();
    // Entry index's animation, else the default with no map.
    cAnimAsset* GetAt(int index);

    unsigned int mDefaultName;   // 0x4 the default animation's name hash
    cAnimAsset* mDefault;        // 0x8 the animation Get answers when the key is not listed
    cHashTable* mMap;            // 0xC
};

#endif
