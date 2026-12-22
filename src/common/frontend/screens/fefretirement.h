// fefretirement.h: FRETIREMENT, one of the menu screens. The factory (0x800BCF98) builds
// cFEFRetirement for that name.
#ifndef FEFRETIREMENT_H
#define FEFRETIREMENT_H

#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;

// The players who retire at the end of the season. In progress.
class cFEFRetirement : public cFEMenuScreen {
public:
    cFEFRetirement(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);

    virtual void Init();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void Unk240();
    virtual bool Unk258(cFEElement* element, int row, int column, int value);

private:
    cFEGridGroup* mCell;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFEScreen* mBatPitchStats;
    char mPad140[0x32e8]; // Not read yet.
};

#endif
