// fedraftorder.h: DRAFTORDER, one of the menu screens. The factory (0x800BCF98) builds
// cFEDraftOrder for that name.
#ifndef FEDRAFTORDER_H
#define FEDRAFTORDER_H

#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fescreen.h"

class cFEFTopBar;
class cFEGridGroup;
class cFEPopup;
class cFETextList;

// The order in which the teams pick, or the picks made so far, one round at a time. A franchise
// shows it for the amateur draft and for the fantasy draft. In progress.
class cFEDraftOrder : public cFEMenuScreen {
public:
    cFEDraftOrder(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);

    virtual void Init();
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void OnGridMove(cFEGridGroup* grid);
    virtual void Unk238();
    virtual void Unk240();

    void Unk80448334();
    // Clears the player information bar and offers it on the navigation bar again.
    void HidePlayerInfo();
    // Fills the list of rounds and the picks of the chosen one.
    void UpdateRounds();
    static void OnLeaveAnswer(int choice, cFEMenuScreen* owner);

private:
    cFEGridGroup* mPicks;
    char mPad138[0x4]; // Not read yet.
    cFETextList* mRoundList;
    cFESpinGroup* mRoundSpin;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFEFTopBar* mTopBar;
    cFEPopup* mPopup;
    int mUnk150;
    int mUnk154;
    int mUnk158;
    int mUnk15C;
    int mShownRounds;
};

#endif
