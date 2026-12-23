// feffarmteam.h: FFARMTEAM, one of the menu screens. The factory (0x800BCF98) builds cFEFFarmTeam
// for that name.
#ifndef FEFFARMTEAM_H
#define FEFFARMTEAM_H

#include "common/frontend/feplayerinfobar.h"
#include "common/database/picklist.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEShapeList;

// The franchise's farm teams: moves players between the active list and the inactive list of a
// team. In progress.
class cFEFFarmTeam : public cFEMenuScreen {
public:
    cFEFFarmTeam(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);
    virtual ~cFEFFarmTeam() {}

    virtual void Init();
    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnButton3(int pad);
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
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void OnGridMove(cFEGridGroup* grid);
    virtual void Unk240();
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);
    virtual bool Unk258(cFEElement* element, int cell, int row, int column);

    // Which list has the player who was picked first.
    enum PICKED { PICKED_NONE, PICKED_ACTIVE, PICKED_INACTIVE };

    // Would swap an active player for an inactive one. Never does, and gives no reason.
    int SwapPlayers(unsigned int active, unsigned int inactive, const unsigned short** reason);

    // Moves the selected player to the other list, or says why it cannot be done.
    void MoveSelectedPlayer();
    // Fills the active and the inactive list of the team.
    void UpdateLists();
    // Whether the player information bar is up.
    bool IsPlayerInfoShown();
    bool IsSelectedInfoShown();
    // Lights the given list and makes it the one in use.
    void SetActiveGrid(cFEGridGroup* grid);
    // Offers the buttons that fit the selected player.
    void UpdateNavBar();
    static void OnMessageClosed(int choice, cFEMenuScreen* owner);
    // The messages of the screen have to be closed with their button.
    static bool MayNotLeave() { return false; }

private:
    cFEGridGroup* mInactiveGrid;
    cFEGridGroup* mActiveGrid;
    cFEGridGroup* mSelectedGrid;
    cFESpinGroup* mTeamSpin;
    cFEShapeList* mTeamLogos;
    cFENavBar* mNavBar;
    cFEPlayerInfoBar* mPlayerInfoBar;
    int mTeam;
    bool mCanChangeTeam;              // Outside a franchise every team can be looked at.
    cPlayerList<40> mActivePlayers;   // 0x158 the rows of mActiveGrid
    cPlayerList<40> mInactivePlayers; // 0x210 the rows of mInactiveGrid
    int mPicked;                      // PICKED
    int mPickedRow;                   // Its row there.
};

#endif
