// feffarmteam.h: FFARMTEAM, one of the menu screens. The factory (0x800BCF98) builds cFEFFarmTeam
// for that name.
#ifndef FEFFARMTEAM_H
#define FEFFARMTEAM_H

#include "common/frontend/feplayerinfobar.h"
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
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual bool Unk258(cFEElement* element, int row, int column, int value);

    int Unk804637F4();

    // Moves the selected player to the other list, or says why it cannot be done.
    void MoveSelectedPlayer();
    // Fills the active and the inactive list of the team.
    void UpdateLists();
    // Whether the player information bar is up.
    int IsPlayerInfoShown();
    // Lights the given list and makes it the one in use.
    void SetActiveGrid(cFEGridGroup* grid);
    // Offers the buttons that fit the selected player.
    void UpdateNavBar();
    static void OnMessageClosed(int choice, cFEMenuScreen* owner);

private:
    cFEGridGroup* mInactiveGrid;
    cFEGridGroup* mActiveGrid;
    cFEGridGroup* mSelectedGrid;
    cFESpinGroup* mTeamSpin;
    cFEShapeList* mTeamLogos;
    cFENavBar* mNavBar;
    cFEPlayerInfoBar* mPlayerInfoBar;
    int mTeam;
    int mUnk154;
    char mPad158[0x170]; // Not read yet.
    int mUnk2C8;
    char mPad2CC[0x4]; // Not read yet.
};

#endif
