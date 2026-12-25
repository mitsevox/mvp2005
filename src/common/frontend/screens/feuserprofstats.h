// feuserprofstats.h: USERPROFSTATS, one of the menu screens. The factory (0x800BCF98) builds
// cFEUserProfStats for that name.
#ifndef FEUSERPROFSTATS_H
#define FEUSERPROFSTATS_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// The statistics of a user profile.
class cFEUserProfStats : public cFEMenuScreen {
public:
    cFEUserProfStats(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);

    virtual void OnEnter();
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);

    // Fills the table with the statistics of the profile.
    void UpdateStats();
    void ListColumns(int* columns, int count);

private:
    enum { NUM_STATS = 14 };

    int mUnk134; // Only set to 0.
    cFEGridGroup* mStats;
    cFESpinGroup* mSpin;
};

#endif
