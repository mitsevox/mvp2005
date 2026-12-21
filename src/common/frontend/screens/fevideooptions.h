// fevideooptions.h: VIDEOOPTIONS, one of the menu screens. The factory (0x800BCF98) builds
// cFEVideoOptions for that name.
#ifndef FEVIDEOOPTIONS_H
#define FEVIDEOOPTIONS_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// The options for the picture. In progress.
class cFEVideoOptions : public cFEMenuScreen {
public:
    cFEVideoOptions(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);
    virtual ~cFEVideoOptions();

    virtual void Update();
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnButton2(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual bool Unk248(int value);
    virtual void GetNextScreen(char* name);

private:
    char mPad134[0x4c]; // Not read yet.
    cFEGridGroup* mCell;
    char mPad184[0x18]; // Not read yet.
};

#endif
