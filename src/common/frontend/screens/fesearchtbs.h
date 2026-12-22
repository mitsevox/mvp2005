// fesearchtbs.h: SEARCHTBS, one of the menu screens. The factory (0x800BCF98) builds cFESearchTbs
// for that name.
#ifndef FESEARCHTBS_H
#define FESEARCHTBS_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEPlayerInfoBar;
class cFETextList;

// Searches the players that the other teams of the franchise offer for trade. In progress.
class cFESearchTbs : public cFEMenuScreen {
public:
    cFESearchTbs(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);

    virtual void OnEnter();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual bool OnPrevious(int pad);
    virtual bool OnPreviousReleased(int pad);
    virtual bool OnNext(int pad);
    virtual bool OnNextReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void OnGridMove(cFEGridGroup* grid);

    void GoBack();
    // Goes to the screen that the layout calls TRADE, with the selected player.
    void GoToTrade();
    // Sorts the players by the selected column, the other way round the second time.
    void SortByColumn();
    // Shows the selected player in the player information bar.
    void ShowPlayerInfo();
    // Puts the player information bar away.
    void HidePlayerInfo();
    void Unk804AB774();
    void UpdateNavBar();

private:
    cFENavBar* mNavBar;
    cFEPlayerInfoBar* mPlayerInfoBar;
    char mPad13C[0x4]; // Not read yet.
    cFEGridGroup* mCell;
    cFESpinGroup* mSpin;
    cFETextList* mSpinList;
    char mPad14C[0x4]; // Not read yet.
    int mUnk150;
    char mPad154[0x400]; // Not read yet.
};

#endif
