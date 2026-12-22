// feplayergridscreen.h: what the screens that pick a player to edit share. No class name is known;
// the names are ours (evidence.tsv).
#ifndef FEPLAYERGRIDSCREEN_H
#define FEPLAYERGRIDSCREEN_H

#include "common/database/picklist.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/fescreen.h"

class cFENavBar;
class cFEPlayerInfoBar;

// The buttons of the bar below the list. The screens add their own.
enum ePlayerGridCommand {
    PLAYER_GRID_BACK,
    PLAYER_GRID_EDIT,
    PLAYER_GRID_INFO,
    PLAYER_GRID_SORT,
    PLAYER_GRID_NUM_COMMANDS
};

// A table of players with their club and its level. One button sorts it, another opens the bar with
// the details of the selected player.
class cFEPlayerGridScreen : public cFEMenuScreen {
public:
    enum { MAX_PLAYERS = 1000 };

    cFEPlayerGridScreen(const char* name, bool visible, bool enabled, int x, int y, int width,
                        int height, int layer);

    virtual void Init();
    virtual void OnEnter();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnGridMove(cFEGridGroup* grid);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

    // Fills the table with the players of a list.
    virtual void ShowList(cPickList<int>* players);
    // Called when another player is selected.
    virtual void OnPlayerSelected() {}
    // Called when the bar with the details closes and when it opens.
    virtual void OnInfoClosed() {}
    virtual void OnInfoOpened() {}

    unsigned int GetSelectedPlayer();
    // Selects a player, or the first one when he is not in the table.
    void SelectPlayer(unsigned int player) {
        int row;
        int count = mGrid->GetRowCount();
        for (row = 0; row < count; ++row) {
            mGrid->SetRow(row);
            if (GetSelectedPlayer() == player)
                break;
        }
        if (row >= count)
            mGrid->SetRow(0);
    }
    void StartAdvance();
    static void OnWaitOver(cFEMenuScreen* owner);
    static void OnWaitDone(cFEMenuScreen* owner);

protected:
    cFEGridGroup* mGrid;
    cFENavBar* mNavBar;
    cFEPlayerInfoBar* mPlayerInfoBar;
    int mCount;      // 0x140
    int mSortColumn; // 0x144
    bool mDescending;
    unsigned int mPlayers[MAX_PLAYERS]; // 0x14C
};

#endif
