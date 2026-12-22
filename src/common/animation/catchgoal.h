#ifndef CATCHGOAL_H
#define CATCHGOAL_H

#include "common/animation/movementgoal.h"

// What a play at a base hands its catch goal. The name is ours. In progress: the kinds of play and
// the values passed with them are unresolved.
struct cBasePlaySetup {
    int mUnk00;           // 0x00: not set by fielding
    COORD3 mBasePoint;    // 0x04: where the fielder goes
    COORD3 mUnk10;        // 0x10: gNoCoords from fielding
    float mHeading;       // 0x1C: the way the fielder faces, in radians
    int mUnk20;           // 0x20: the kind of play at the base
    int mUnk24;           // 0x24: value supplied by the fielding command
    int mUnk28;           // 0x28: value supplied by the fielding command
    int mUnk2C;           // 0x2C: value supplied by the fielding command
};

// The fielding catch goal built inside an animation action. Its name follows the
// catchgoal.cpp path in retail. In progress: only the fields used here are modeled.
class cCatchGoal : public cMovementRequest {
public:
    void Reset();
    int Update(cPlayer* player);
    void SelectMovement(cPlayer* player, cChooseTarget* target, int event, COORD3* points,
                        int* selection, int pointCount, float time);
    bool HasSameGoal(const cCatchGoal* other);
    cCatchGoal* SetDestination(const COORD3& destination);
    cCatchGoal* SelectAnimation(int animation);
    cCatchGoal* SetFlag16(int enabled);
    cCatchGoal* SetFlag15(int enabled);
    cCatchGoal* EnableFlag12();
    cCatchGoal* Unk8027DE3C(const COORD3& first, const COORD3& second);
    cCatchGoal* Unk8027DE88(const COORD3& first, const COORD3& second);
    cCatchGoal* SelectAnimation8();
    cCatchGoal* EnableFlag18();
    cCatchGoal* Unk8027DF1C(int mode);
    void SetUnk7CTo2();
    cCatchGoal* Unk8027DF88(int index);
    cCatchGoal* Unk8027DFA8(int index);
    void Unk8027DFBC(int index, const COORD3& point);
    cCatchGoal* Unk8027E008(int index);
    void Unk8027E01C(int index, const COORD3& point);
    void SetUnkA0(int index);
    cCatchGoal* SetFlag23(int enabled);
    int GetAnimation() const { return mAnimation; }
    bool HasFlag12();
    int GetFlag12() const { return mFlag12; }
    COORD3 GetCatchTargetPoint();
    float GetCombinedTime();

private:
    cBasePlaySetup mBasePlay; // 0x48: the play at a base, copied in by fn_802859A4
    int mAnimation;      // 0x78: requested animation selector
    int mUnk7C;          // 0x7C: request mode written by fielding
    char mPad80[4];       // 0x80: unused by these routines
    float mUnk84;        // 0x84: timing value supplied by fielding
    char mPad88[0x14];    // 0x88: unused by these routines
    int mUnk9C;          // 0x9C: secondary request mode
    int mUnkA0;          // 0xA0: table index selected by fielding
    COORD3 mTargetPoint; // 0xA4: explicit point to aim toward
    COORD3 mUnkB0;       // 0xB0: first of two supplied vectors
    COORD3 mUnkBC;       // 0xBC: second of two supplied vectors
    char mPadC8[0xC];     // 0xC8: unused by these routines
    float mUnkD4;        // 0xD4: offset added to the timing value
    char mPadD8[0x10];    // 0xD8: unused by these routines
    // 0xE8: request flags. Unnamed bits are unused by these routines.
    unsigned int mUseTargetPoint : 1;
    unsigned int : 5;
    unsigned int mUseAnimation : 1;
    unsigned int : 1;
    unsigned int mFlag23 : 1;
    unsigned int : 2;
    unsigned int mFlag20 : 1;
    unsigned int mFlag19 : 1;
    unsigned int mFlag18 : 1;
    unsigned int : 1;
    unsigned int mFlag16 : 1;
    unsigned int mFlag15 : 1;
    unsigned int mFlag14 : 1;
    unsigned int : 1;
    unsigned int mFlag12 : 1;
    unsigned int : 12;
};

// Copies the play at a base into the goal.
extern "C" void fn_802859A4(cCatchGoal* goal, const cBasePlaySetup* setup);
// Sets the scene time in seconds at which the fielder catches the ball.
extern "C" cCatchGoal* fn_8027DD54(cCatchGoal* goal, float time);
// Sets the direction the fielder faces and the velocity carried into the catch.
extern "C" cCatchGoal* fn_8027DB38(cCatchGoal* goal, const COORD3& direction, const COORD3& velocity);

#endif
