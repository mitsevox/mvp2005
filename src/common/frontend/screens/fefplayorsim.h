// fefplayorsim.h: FPLAYORSIM, one of the menu screens. The factory (0x800BCF98) builds
// cFEFPlayOrSim for that name.
#ifndef FEFPLAYORSIM_H
#define FEFPLAYORSIM_H

#include "common/frontend/fescreen.h"

// The choice between playing the user's next game and simulating it. In progress.
class cFEFPlayOrSim : public cFEMenuScreen {
public:
    cFEFPlayOrSim(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual bool Unk210(int pad);
    virtual bool Unk248(cFEElement* element);

    void ReadMeterWidth();

private:
    int mMeterWidth;
    int mUnk138;
    int mUnk13C;
    int mUnk140;
    int mUnk144;
    char mPad148[0x8]; // Not read yet.
};

#endif
