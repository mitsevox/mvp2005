#ifndef FIELDERAIPRIVATE_H
#define FIELDERAIPRIVATE_H

#include "common/ai/fielder/fieldercoords.h"

// The fielder AI's private state. The name follows EA's source path and the offsets come from the
// selection methods. In progress. The known layout covers the alignment base and two lists.
class cFielderAIPrivate : public cDefensiveAlignments {
public:
    int GetPrimaryFielderSlot(int index);
    int GetSecondaryFielderSlot(int index);
    bool HasPrimaryFielderSlot(int slot);
    bool HasSecondaryFielderSlot(int slot);

private:
    // The scene constructor stays private while the remaining virtual bases are unresolved.
    cFielderAIPrivate(cScene* scene);

    char mPad9C[0x794 - 0x9C];     // 0x09C unresolved bases and state through 0x793
    int mSecondaryFielderCount;    // 0x794
    int mPrimaryFielderCount;      // 0x798
    int mSecondaryFielderSlots[3]; // 0x79C
    int mPrimaryFielderSlots[3];   // 0x7A8
};

#endif
