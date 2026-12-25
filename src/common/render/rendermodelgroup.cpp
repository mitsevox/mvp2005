// rendermodelgroup.cpp: finds the parts of a model by their names, to draw them or leave them out. Built
// inside render_all.cpp; the file name is ours.
#include "native_render_model.h"
#include "native_render_resources.h"

// For each slot the next one with the same name. All the models share this one table.
extern int gNextGroupSlot[RenderModelGroupSlots::kSlotCount];

// Starts with an empty table and no shared-name chains.
RenderModelGroupSlots::RenderModelGroupSlots()
{
    mCount = 0;
    mUsesChains = 0;
    Reset();
}

// Enables every group assigned to a slot.
void RenderModelGroupSlots::EnableAll()
{
    for (int i = 0; i < mCount; ++i) {
        if (mSlots[i])
            mSlots[i]->mIsVisible = 1;
    }
}

// Clears the group pointers and terminates the chains when linking is enabled.
void RenderModelGroupSlots::Reset()
{
    for (int i = 0; i < kSlotCount; ++i) {
        mSlots[i] = 0;
        if (mUsesChains)
            gNextGroupSlot[i] = kEndOfChain;
    }
    mCount = 0;
}

// EA's slip: the count goes up before it is tested and stays up. The last slot is never given to a group that
// is not in the list, and with too many groups EnableAll reads past the end of the table.
void RenderModelGroupSlots::Bind(EAGL::Model* model, const char* const* names, int count, int usesChains)
{
    mUsesChains = usesChains;
    Reset();
    int groupCount = model->GetGroupCount();
    mCount = count;
    for (int i = 0; i < groupCount; ++i) {
        // The part of the name before the tilde is what counts.
        char base[128];
        char name[128];
        int slot = kNoSlot;
        strcpy(name, model->GetGroupName(i));
        char* tilde = strchr(name, '~');
        if (!tilde) {
            strcpy(base, name);
        } else {
            int length = tilde - name;
            strncpy(base, name, length);
            base[length] = 0;
        }
        bool isFound = false;
        for (int j = 0; j < count; ++j) {
            if (strncmp(names[j], base, strlen(names[j])) == 0) {
                slot = j;
                isFound = true;
                break;
            }
        }
        if (!isFound) {
            slot = mCount++;
            if (mCount >= kSlotCount)
                slot = kNoSlot;
        }
        if (slot != kNoSlot) {
            if (mSlots[slot]) {
                int last = slot;
                if (mUsesChains) {
                    while (gNextGroupSlot[last] != kEndOfChain)
                        last = gNextGroupSlot[last];
                }
                slot = mCount++;
                if (mCount >= kSlotCount)
                    slot = kNoSlot;
                if (slot == kNoSlot)
                    continue;
                if (mUsesChains)
                    gNextGroupSlot[last] = slot;
            }
            mSlots[slot] = model->GetGroup(i);
            if (mUsesChains)
                gNextGroupSlot[slot] = kEndOfChain;
        }
    }
}

// Activates the selected slot and any slots sharing its name.
void RenderModelGroupSlots::Enable(int index)
{
    if (mUsesChains) {
        while (index != kEndOfChain) {
            if (mSlots[index])
                mSlots[index]->mIsVisible = 1;
            index = gNextGroupSlot[index];
        }
    } else if (mSlots[index]) {
        mSlots[index]->mIsVisible = 1;
    }
}

// Deactivates the selected slot and any slots sharing its name.
void RenderModelGroupSlots::Disable(int index)
{
    if (mUsesChains) {
        while (index != kEndOfChain) {
            if (mSlots[index])
                mSlots[index]->mIsVisible = 0;
            index = gNextGroupSlot[index];
        }
    } else if (mSlots[index]) {
        mSlots[index]->mIsVisible = 0;
    }
}
