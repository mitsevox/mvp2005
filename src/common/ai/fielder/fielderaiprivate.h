#ifndef FIELDERAIPRIVATE_H
#define FIELDERAIPRIVATE_H

// The fielder AI's private state. The name follows EA's source path and the offsets come from the
// selection methods. In progress. This partial layout describes the two lists only.
class cFielderAIPrivate {
public:
    int GetPrimaryFielderSlot(int index);
    int GetSecondaryFielderSlot(int index);
    bool HasPrimaryFielderSlot(int slot);
    bool HasSecondaryFielderSlot(int slot);

private:
    // Layout prefix through 0x793. Includes the target's alignment base at 0x000 and unresolved
    // bases and state after it.
    char mPad0[0x794];
    int mSecondaryFielderCount;    // 0x794
    int mPrimaryFielderCount;      // 0x798
    int mSecondaryFielderSlots[3]; // 0x79C
    int mPrimaryFielderSlots[3];   // 0x7A8
};

#endif
