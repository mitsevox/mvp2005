#ifndef MOVEMENTGOAL_H
#define MOVEMENTGOAL_H

#include "realcore/realmath.h"

class cPlayer;
class cPlayerAction;
class cPlayerActionLink;
class cGoalMovement;
class cChooseTarget;

extern "C" int fn_8027D390(cPlayerAction* firstAction, float* time, COORD3* position,
                            COORD3* secondPosition, float* heading);

// The common movement request fields set by the action initializer. In progress.
class cMovementRequest {
public:
    cPlayerAction* GetNextAction();
    bool IsRunner(const cPlayer* player);
    bool IsRunnerSlot(int slot);
    // Records a point to move to as given, without putting it on the field plane.
    void StoreDestination(COORD3 destination) {
        mDestination = destination;
        mHasDestination = 1;
    }
    COORD3 GetDestination() const { return mDestination; }
    COORD3 GetDirection() const { return mDirection; }
    void SetUnk34(int value) { mUnk34 = value; }
    void SetUnk38(int value) { mUnk38 = value; }
    void SetUnk40(int value) { mUnk40 = value; }

    int mKind;              // 0x00: goal kind selected on reset
    cGoalMovement* mMovement; // 0x04: movement request embedded in the action
    char mPad08[4];         // 0x08: remaining common request state
    int mUnk0C;             // 0x0C: result propagated from the embedded movement request
    COORD3 mDestination;    // 0x10: requested movement point on the field
    COORD3 mDirection;      // 0x1C: direction vector handled by the shared goal code
    int mHasDestination;   // 0x28: whether the movement point was supplied
    int mHasDirection;     // 0x2C: whether the direction was supplied
    char mPad30[4];        // 0x30: other flags handled by the shared goal code
    int mUnk34;             // 0x34: shared setup value, default 2
    int mUnk38;             // 0x38: shared setup value compared between actions
    char mPad3C[4];         // 0x3C: setup value not read here
    int mUnk40;             // 0x40: value used to look up the player's movement allowance
    cPlayerAction* mAction; // 0x44: action that owns this goal
};

extern "C" COORD3 GetMovementBasePoint(cMovementRequest* request, int base);
extern "C" void fn_8027A898(cMovementRequest* request, COORD3 direction);

// The inner movement request prepared in every animation action. In progress.
class cGoalMovement : public cMovementRequest {
public:
    void Reset();
    void ClearResult();
    cGoalMovement* SetDestination(COORD3 destination);
    cGoalMovement* SetBase(int base);
    cGoalMovement* SetDirection(COORD3 direction);
    void SetUnk74(float value);
    cGoalMovement* SetUnk80(float value);
    cGoalMovement* SetUnk84(float value);
    bool HasUnkNodeKind();
    int Update(cPlayer* player);
    int UpdateMode64(cPlayer* player);
    int GetCandidateAnimationIds(int mode, unsigned int* animationIds);
    void AddCandidateAnimationId(unsigned int* animationIds, unsigned int animationId, int* count);
    COORD3 GetMovementDestination();
    int HasMovementDirection();
    COORD3 GetMovementDirection();
    int GetMovementAllowance();
    int GetMovementSetup();
    int ClearAlternateMovement();
    int ClearAlternateMovementForSelection();

    char mPad48[4];      // 0x48: goal link set by the action initializer
    int mUnk4C;          // 0x4C: movement selection result
    int mUnk50;          // 0x50: cleared before selecting a movement
    int mUnk54;          // 0x54: cleared before selecting a movement
    int mUnk58;          // 0x58: cleared before selecting a movement
    int mBase;           // 0x5C: destination base, -1 when absent
    char mPad60[0x10];   // 0x60: remaining movement state
    float mUnk70;        // 0x70: initially -1
    float mUnk74;        // 0x74: positive override used in request comparison
    float mUnk78;        // 0x78: movement measure copied from the owning player
    float mUnk7C;        // 0x7C: initially -1
    float mUnk80;        // 0x80: value propagated from a goal that supplies the override
    float mUnk84;        // 0x84: movement measure used in request comparison
    float mUnk88;        // 0x88: initially 0
    char mPad8C[0xC];   // 0x8C: remaining movement state
    int mUnk98;          // 0x98: initially 0
    char mPad9C[0xBC];  // 0x9C: remaining movement state
    float mUnk158;       // 0x158: initially 0
    float mUnk15C;       // 0x15C: initially 0
    int mUnk160;         // 0x160: initially 0
    COORD3 mUnk164;     // 0x164: vector cleared before use
    COORD3 mUnk170;     // 0x170: second vector cleared before use
    int mUnk17C;         // 0x17C: initially 5
    int mUnk180;         // 0x180: initially 2
    float mUnk184;       // 0x184: initially 0
    float mUnk188;       // 0x188: initially 1
    // 0x18C: movement choices and overrides, observed in retail's bit loads and stores.
    signed int mUnkMode : 8;
    unsigned int mAlternateMovement : 1;
    unsigned int mSuppressAlternateMovement : 1;
    unsigned int mHasAlternateDirection : 1;
    unsigned int mUnkFlag11 : 1;
    unsigned int mUseUnk74 : 1;
    unsigned int mUseUnk80 : 1;
    unsigned int mUnkFlags14 : 4;
    unsigned int mFlag13 : 1;
    unsigned int mFlag12 : 1;
    unsigned int : 12;

private:
    int SelectMovementForPlayer(cPlayer* player);
    int EvaluateMode64(cPlayer* player);
    int SelectMovementForCurrentAnimation(cPlayer* player);
    int SelectSpecialMovement(cPlayer* player);
    void SetFallbackMovementAnimation(cPlayer* player);
    float GetMovementSpeed(cPlayer* player, cChooseTarget* target);
    float CalculateMovementSpeed(cPlayer* player, cChooseTarget* target, int setup, float* measurement);
};

// The payload initialized by animation action kind 0. In progress.
class cActionGoal0 : public cMovementRequest {
public:
    void Reset();
    void SetUnk48(int value) { mUnk48 = value; }

private:
    int mUnk48;            // 0x48: choice inspected by the update
    int mUnk4C;            // 0x4C: stage of the selected animation
};

// The payload initialized by animation action kind 3. In progress.
class cActionGoal3 : public cMovementRequest {
public:
    void Reset();
    void SetUnk48(int value) { mUnk48 = value; }

private:
    int mUnk48;            // 0x48: reset to zero and tested by the goal update
};

// The payload initialized by animation action kind 9, a wait. In progress: no field of its own is
// known.
class cActionGoal9 : public cMovementRequest {
};
// Sets how long the wait lasts, and returns it.
extern "C" cMovementRequest* fn_802A2DC0(cMovementRequest* goal, float seconds);

// The payload initialized by animation action kind 17, a batter's step in the box. In progress.
class cActionGoal17 : public cMovementRequest {
public:
    void SetUnk48(int value) { mUnk48 = value; }

private:
    int mUnk48;            // 0x48: 1, 2 or 3, supplied by the batter's AI
};

// The payload initialized by animation action kind 11. In progress.
class cActionGoal11 : public cMovementRequest {
public:
    void Reset();

private:
    unsigned int mAnimation; // 0x48: selector read by the goal update
    int mStarted;            // 0x4C: latch set when the animation is applied
};

// The payload initialized by animation action kind 12. In progress: what tells its modes apart is
// unresolved; the runners slide, dive and take their leads with it.
class cActionGoal12 : public cMovementRequest {
private:
    int mMode;             // 0x48: chosen by the setup calls below
    char mPad4C[0x18];     // 0x4C: remaining state
    float mUnk64;          // 0x64: a value from 0 to 1 supplied by the caller
    char mPad68[4];        // 0x68: remaining state
    float mUnk6C;          // 0x6C: value supplied with the destination
};

// Send the goal to a destination in one of its modes, and return the goal.
extern "C" cActionGoal12* fn_802899E8(cActionGoal12* goal, const COORD3& destination, float value);
extern "C" cActionGoal12* fn_80289AB0(cActionGoal12* goal, const COORD3& destination, float value);
extern "C" cActionGoal12* fn_80289B14(cActionGoal12* goal, const COORD3& destination, float value);
// Sets the goal's +0x64, kept from 0 to 1.
extern "C" void fn_802898FC(cActionGoal12* goal, float value);

// The payload initialized by animation action kind 13. In progress.
class cActionGoal13 : public cMovementRequest {
public:
    void Reset();
    cActionGoal13* SetAlternatePlayer(cPlayer* player, int enabled);
    cActionGoal13* SetDirection(COORD3 direction);
    int UpdateWithAlternateMovement(cPlayer* player, cPlayer* otherPlayer);
    bool HasSameAlternateMovement(const cActionGoal13* other) const;
    void SelectMovement(cPlayer*, cChooseTarget* target, int, COORD3* points,
                        int* selection, int pointCount, float);

private:
    int EvaluateAlternateMovement(cPlayer* player, cPlayer* otherPlayer);

    int mUnk48;            // 0x48: enables the alternate movement path
    cPlayer* mOtherPlayer; // 0x4C: player supplying movement to compare
    COORD3 mUnk50;        // 0x50: saved alternate player destination
    char mPad5C[4];       // 0x5C: remaining payload state
    int mUnk60;            // 0x60: state checked before alternate movement
    int mUnk64;            // 0x64: updated by the alternate movement path
    int mUnk68;            // 0x68: cleared at reset
    int mUnk6C;            // 0x6C: cleared at reset
};

// The payload initialized by animation action kind 16. In progress.
class cActionGoal16 : public cMovementRequest {
public:
    void SetUnk48(int value) { mUnk48 = value; }

private:
    int mUnk48;            // 0x48: 8 or 9, supplied by fielding
};

// The payload initialized by animation action kind 7. In progress.
class cActionGoal7 : public cMovementRequest {
public:
    void Reset();
};

// The movement payload for animation action kind 4. In progress.
class cMovementGoal4 : public cMovementRequest {
public:
    void Reset();
    cMovementGoal4* SetDestination(COORD3 destination);
    cMovementGoal4* SetBase(int base);
    void EnableFlag13();
    cMovementGoal4* SetDirection(COORD3 direction);
    cMovementGoal4* SetUnk4C(float value);
    cMovementGoal4* SetUnk54(float value);
    cMovementGoal4* SetUnk5C(float value);
    bool IsEligible(cPlayer* player);
    bool HasUnkNodeKind();
    void Update(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int kind,
                        COORD3* points, int* selection, int pointCount, float time);
    bool HasSameMovement(const cMovementGoal4& other, cPlayer* player, cChooseTarget* target);

private:
    int mBase;            // 0x48: requested base, -1 when absent
    float mUnk4C;        // 0x4C: positive motion override
    int mUseUnk4C;       // 0x50: whether the override is active
    float mUnk54;        // 0x54: movement value forwarded to the inner request
    int mHasUnk54;       // 0x58: whether that value was supplied
    float mUnk5C;        // 0x5C: movement value forwarded to the inner request, default -1
    int mFlag13;          // 0x60: 1 when inner movement flag 13 is set
};

int CountLinkedActions(cPlayerAction* action);
extern "C" cPlayerActionLink* FindActionChainFirst(cPlayerActionLink* link, int);
extern "C" cPlayerActionLink* FindActionChainLast(cPlayerActionLink* link);
// Sets the point an alternate player's movement goal runs to.
extern "C" cActionGoal13* fn_80298F30(cActionGoal13* goal, COORD3 destination);
extern "C" int fn_8027D670(cPlayerAction* action, cPlayer* player, int option);

#endif
