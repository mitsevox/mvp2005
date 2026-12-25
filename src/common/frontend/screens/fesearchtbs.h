// fesearchtbs.h: SEARCHTBS, one of the menu screens. The factory (0x800BCF98) builds cFESearchTbs
// for that name.
#ifndef FESEARCHTBS_H
#define FESEARCHTBS_H

#include "common/database/picklist.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEPlayerInfoBar;
class cFETbPlayerInfo;
class cFETextList;

// Searches the players that the other teams of the franchise offer for trade.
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
    void ListPlayers();
    void ShowSelectedPlayer();
    void UpdateNavBar();

private:
    enum { COMMAND_BACK, COMMAND_TRADE, COMMAND_SORT, COMMAND_SHOW_INFO, COMMAND_HIDE_INFO };
    enum { COLUMN_POSITION, COLUMN_NAME, COLUMN_RATING, COLUMN_TEAM, COLUMN_LEVEL };

    cFENavBar* mNavBar;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFETbPlayerInfo* mPlayerInfo;
    cFEGridGroup* mCell;
    cFESpinGroup* mSpin;
    cFETextList* mSpinList;
    cPickListOf<int, 250> mPlayers;
    int mSortColumn;
    bool mIsDescending; // how the next sort of that column goes
};

#endif
