// fefsimperinning.h: FSIMPERINNING, one of the menu screens. The factory (0x800BCF98) builds
// cFEFsimperinning for that name.
#ifndef FEFSIMPERINNING_H
#define FEFSIMPERINNING_H

#include "common/frontend/fescreen.h"

// Simulates a game of the franchise inning by inning, with the options when to step in. In
// progress.
class cFEFsimperinning : public cFEMenuScreen {
public:
    cFEFsimperinning(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

    void UpdateNavBar();

private:
    int mUnk134;
    char mPad138[0x18]; // Not read yet.
    cFEGroup* mOptions;
    char mPad154[0x10]; // Not read yet.
    float mUnk164;
    char mPad168[0x10]; // Not read yet.
};

#endif
