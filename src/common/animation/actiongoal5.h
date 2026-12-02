#ifndef ACTIONGOAL5_H
#define ACTIONGOAL5_H

#include "realcore/realmath.h"

class cPlayer;

// Fielding's action kind 5 payload. In progress: the original class name and
// layout outside these stores remain unresolved.
class cActionGoalUnk5 {
public:
    void Reset();
    void SetDestination(COORD3 destination);
    void SetTargetPlayer(cPlayer* player);
    void SelectAnimation(int animation);
    int GetSelection(cPlayer* player);
    float GetSelectionTime();

private:
    int GetSelectionForPlayer(cPlayer* player);
    void ReadSelection(float* time, int* selection);

    int mMode;              // 0x00: mode read when selecting an animation
    char mPad04[0xC];       // 0x04: other action state
    COORD3 mDestination;    // 0x10: point supplied by fielding
    char mPad1C[0xC];       // 0x1C: other positional state
    int mHasDestination;    // 0x28: the caller supplied a destination
    char mPad2C[0x1C];      // 0x2C: other action state
    int mAnimation;         // 0x48: requested animation selector
    int mUnk4C;             // 0x4C: word cleared when the action is prepared
    cPlayer* mTargetPlayer; // 0x50: other player used in selector 23 or 24
    unsigned int mUnk54;    // 0x54: opaque word cleared when the action is prepared
    char mPad58[8];         // 0x58: other action state
    int mUnk60;             // 0x60: word cleared when the action is prepared
};

#endif
