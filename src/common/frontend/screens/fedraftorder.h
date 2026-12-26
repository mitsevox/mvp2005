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
// shows it for the amateur draft and for the fantasy draft.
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
    virtual void OnBeginFrame();
    virtual void OnEndFrame();

    // Shows the player of the selected pick in the information bar, or closes the bar when the turn
    // is still open.
    void ShowPlayerInfo();
    // Clears the player information bar and offers it on the navigation bar again.
    void HidePlayerInfo();
    // Fills the list of rounds and the picks of the chosen one.
    void UpdateRounds();
    static void OnLeaveAnswer(int choice, cFEMenuScreen* owner);
    static void OnAdvanceAnswer(int choice, cFEMenuScreen* owner);

private:
    // What the button of the navigation bar does: shows or hides the player information bar.
    enum eCommand { COMMAND_INFO };

    cFEGridGroup* mPicks;
    char mPad138[0x4]; // Not read yet.
    cFETextList* mRoundList;
    cFESpinGroup* mRoundSpin;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFEFTopBar* mTopBar;
    cFEPopup* mPopup;
    bool mIsReview;          // the picks made so far, not the order before the draft
    bool mIsStaffDraft;      // the order of the draft of the staff
    bool mAsksBeforeLeaving; // the staff has been drafted already, so going back undoes it
    bool mHasRounds;         // there is more than one round to choose from
    int mShownRounds;
};

#endif
