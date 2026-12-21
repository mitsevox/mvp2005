#ifndef CATCHGOAL_H
#define CATCHGOAL_H

#include "realcore/realmath.h"

// The fielding catch goal built inside an animation action. Its name follows the
// catchgoal.cpp path in retail. In progress: only the fields used here are modeled.
class cCatchGoal {
public:
    cCatchGoal* SetDestination(COORD3 destination);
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
    COORD3 GetCatchTargetPoint();
    float GetCombinedTime();

private:
    char mPad00[0x10];    // 0x00: action goal data unused by these routines
    COORD3 mDestination; // 0x10: supplied fielding position
    char mPad1C[0xC];     // 0x1C: other position state unused by these routines
    int mHasDestination; // 0x28: a destination has been supplied
    char mPad2C[0x4C];    // 0x2C: other goal state unused by these routines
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

#endif
