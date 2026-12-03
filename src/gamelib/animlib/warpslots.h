#ifndef GAMELIB_ANIMLIB_WARPSLOTS_H
#define GAMELIB_ANIMLIB_WARPSLOTS_H

// In progress. Only the two fixed banks used by the slot bookkeeping are declared here.
class cWarpObject
{
public:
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

    char mPad00[0x1C]; // Unrecovered base subobjects and state before the slot banks.
    Slot mSlots[kSlotCount];
    Slot mAlternateSlots[kSlotCount];
};

#endif
