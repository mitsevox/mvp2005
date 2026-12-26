// fetradeblock.h: TRADEBLOCK, one of the menu screens. The factory (0x800BCF98) builds
// cFETradeBlock for that name.
#ifndef FETRADEBLOCK_H
#define FETRADEBLOCK_H

#include "common/database/picklist.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEPlayerInfoBar;
class cFETbPlayerInfo;

// The players that a franchise team offers for trade.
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
    virtual void OnTopBarChange(int value, int value2);
    virtual void OnEndFrame();
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);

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
    // Marks the players of the team who are on offer.
    void MarkOfferedPlayers();
    void ShowSelectedPlayer();
    // Offers the buttons that fit the list in use.
    void UpdateNavBar();
    void AddSelectedPlayer();
    void RemoveSelectedPlayer();
    void ShowInfo();
    static bool IsOffered(unsigned int team, unsigned int player);
    void ShowSide();
    void AskAdd();
    static void OnAddAnswer(int choice, cFEMenuScreen* owner);
    void AskRemove();
    static void OnRemoveAnswer(int choice, cFEMenuScreen* owner);
    void ClosePlayerInfo();

private:
    // What the buttons of the bar do.
    enum eCommand {
        COMMAND_BACK,
        COMMAND_ADD,
        COMMAND_REMOVE,
        COMMAND_SHOW_INFO,
        COMMAND_HIDE_INFO
    };

    enum {
        MAX_OFFERED = 3
    };

    cFENavBar* mNavBar;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFETbPlayerInfo* mPlayerCard;
    cFEGridGroup* mTeam;
    cFEGridGroup* mBlock;
    int mTeamKey;
    cPlayerList<40> mPlayers; // 0x14C those of the team
    cFEGridGroup* mActiveGrid;
};

#endif
