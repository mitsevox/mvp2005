// fefmgrdecision.h: FMGRDECISION, one of the menu screens. The factory (0x800BCF98) builds
// cFEFMgrDecision for that name.
#ifndef FEFMGRDECISION_H
#define FEFMGRDECISION_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEPopup;

// The franchise's main menu, one day after the other: play or simulate the day, manage the team,
// read the e-mail. In progress.
class cFEFMgrDecision : public cFEMenuScreen {
public:
    cFEFMgrDecision(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);

    virtual void Init();
    virtual void Update();
    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual void GetNextScreen(char* name);
    virtual void Unk290();

    void SetNextScreen(const char* name);

private:
    char mPad134[0x4]; // Not read yet.
    cFEGridGroup* mFranchiseGrid;
    cFEGroup* mFranchiseGroup;
    cFEPopup* mPopup;
    char mPad144[0xc]; // Not read yet.
    char mNextScreen[16];
    char mPad160[0xc]; // Not read yet.
};

#endif
