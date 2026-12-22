#ifndef GAMELIB_ANIMLIB_WARPSLOTS_H
#define GAMELIB_ANIMLIB_WARPSLOTS_H

#include "gamelib/animlib/posenode.h"

class cChooseContext;

// In progress. Only the two fixed banks used by the slot bookkeeping are declared here.
class cWarpObject : public cPoseNode
{
public:
    // hipsNode is the number of the hips in the skeleton.
    cWarpObject(cChooseContext* context, void* skeleton, int hipsNode);
    virtual ~cWarpObject();
    void ClearSlotMarks(int flags);
    int MarkSlotByKey(int flags, unsigned int key, float);

private:
    enum { kSlotCount = 15, kAlternateBank = 8 };

    struct Slot
    {
        int mMarked;
        unsigned int mKey;
        char mPad08[0x0C]; // Ownership payload following the stored key.
    };

    char mPad18[0x04]; // Unrecovered state before the slot banks.
    Slot mSlots[kSlotCount];
    Slot mAlternateSlots[kSlotCount];
    char mPad274[0x2C]; // The rest of the 0x2A0 bytes that the asset manager allocates.
};

#endif
