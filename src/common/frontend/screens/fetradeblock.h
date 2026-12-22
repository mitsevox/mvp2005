// fetradeblock.h: TRADEBLOCK, one of the menu screens. The factory (0x800BCF98) builds
// cFETradeBlock for that name.
#ifndef FETRADEBLOCK_H
#define FETRADEBLOCK_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEPlayerInfoBar;

// The players that a franchise team offers for trade. In progress.
class cFETradeBlock : public cFEMenuScreen {
public:
    cFETradeBlock(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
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
    virtual void OnNavBar(int command, int pad);
    virtual void OnGridMove(cFEGridGroup* grid);
    virtual void Unk230(int value, int value2);
    virtual void Unk240();
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

    void SetTeam(int team);
    int GetTeam();
    cFEGridGroup* GetActiveGrid();
    void UpdateLists();

    // Lights the given list and makes it the one in use.
    void SetActiveGrid(cFEGridGroup* grid);
    // Fills the list of the players of the team.
    void UpdateTeam();
    // Fills the list of the players who are offered.
    void UpdateBlock();
    void Unk804A8750();
    // Offers the buttons that fit the list in use.
    void UpdateNavBar();
    void Unk804A8B9C();
    void Unk804A8C1C();
    void Unk804A8CE8();
    void ShowSide();
    void Unk804A90C8();
    static void OnAddAnswer(int choice, cFEMenuScreen* owner);
    void Unk804A9228();
    static void OnRemoveAnswer(int choice, cFEMenuScreen* owner);
    void ClosePlayerInfo();

private:
    char mPad134[0x4]; // Not read yet.
    cFEPlayerInfoBar* mPlayerInfoBar;
    char mPad13C[0x4]; // Not read yet.
    cFEGridGroup* mTeam;
    cFEGridGroup* mBlock;
    int mTeamKey;
    char mPad14C[0xb8]; // Not read yet.
    cFEGridGroup* mActiveGrid;
};

#endif
