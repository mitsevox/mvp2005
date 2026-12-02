#ifndef MOVEMENTGOAL_H
#define MOVEMENTGOAL_H

#include "realcore/realmath.h"

class cPlayer;
class cPlayerAction;
class cGoalMovement;
class cChooseTarget;

// The common movement request fields set by the action initializer. In progress.
class cMovementRequest {
public:
    int mKind;              // 0x00: goal kind selected on reset
    cGoalMovement* mMovement; // 0x04: movement request embedded in the action
    char mPad08[4];         // 0x08: remaining common request state
    int mUnk0C;             // 0x0C: result propagated from the embedded movement request
    COORD3 mDestination;    // 0x10: requested movement point on the field
    char mPad1C[0xC];       // 0x1C: direction vector handled by the shared goal code
    int mHasDestination;   // 0x28: whether the movement point was supplied
    char mPad2C[8];        // 0x2C: flags handled by the shared goal code
    int mUnk34;             // 0x34: shared setup value, default 2
    int mUnk38;             // 0x38: shared setup value compared between actions
    char mPad3C[4];         // 0x3C: setup value not read here
    int mUnk40;             // 0x40: value used to look up the player's movement allowance
    cPlayerAction* mAction; // 0x44: action that owns this goal
};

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
    void Update(cPlayer* player);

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
    unsigned int mUnkFlags8 : 2;
    unsigned int mUnkFlags10 : 2;
    unsigned int mUseUnk74 : 1;
    unsigned int mUseUnk80 : 1;
    unsigned int mUnkFlags14 : 4;
    unsigned int mFlag13 : 1;
    unsigned int mFlag12 : 1;
    unsigned int : 12;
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

#endif
