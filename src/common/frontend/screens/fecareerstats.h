// fecareerstats.h: CAREERSTATS, one of the menu screens. The factory (0x800BCF98) builds
// cFECareerStats for that name.
#ifndef FECAREERSTATS_H
#define FECAREERSTATS_H

#include "common/database/picklist.h"
#include "common/database/seasoncalendar.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEPlayerInfoBar;
class cFETextList;

// Picks the player whose career statistics the next screen shows. The list on the left has the
// teams of a level, the positions or the letters, and the one on the right the players of the group
// picked there.
class cFECareerStats : public cFEMenuScreen {
public:
    // The commands of the buttons.
    enum eCommand { COMMAND_SHOW_CAREER, COMMAND_BACK };

    enum eActiveList { ACTIVE_GROUPS, ACTIVE_PLAYERS };
    // What the list on the left has.
    enum eGrouping { GROUP_BY_TEAM, GROUP_BY_POSITION, GROUP_BY_LETTER };
    // The lists to fill.
    enum eFill { FILL_NONE = -1, FILL_GROUPS, FILL_PLAYERS, FILL_BOTH };
    enum {
        MAX_TEAMS = 40,
        MAX_TEAM_PLAYERS = 120,
        MAX_ALL_PLAYERS = 3250,
        NUM_POSITION_ROWS = 10,
        MAX_POSITION_PLAYERS = 250,
        NUM_LETTERS = 26,
        PAGE_ROWS = 10
    };

    cFECareerStats(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);
    virtual ~cFECareerStats() {}

    virtual void Init();
    virtual void Update();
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
    virtual bool OnPrevious2(int pad);
    virtual bool OnPrevious2Released(int pad);
    virtual bool OnNext2(int pad);
    virtual bool OnNext2Released(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);
    virtual bool OnRightClick(cFEElement* element, int cell, int row, int column);

    void SetActiveList(int list);
    void Refresh(int fill, int group, int player);
    static void OnPlayerInfoClosed();
    bool IsPlayerInfoShown();
    int GetOtherList(int list);
    int GetLevel();

    // Lights the list in use.
    void LightActiveList();
    void FillLists(int fill, int group, int player);
    bool HasPlayer1();
    bool HasPlayer2();
    void UpdateNavBar();
    // Puts the player information bar away and shows the scroll buttons of the list in use.
    void HidePlayerInfo();
    void UpdatePlayerInfo();
    cFEGridGroup* GetActiveGrid();
    int GetRowOfPosition(int position);

private:
    // Makes the lists of teams of the four levels.
    void ListTeams();
    // Sorts the players of a level into the groups.
    void GroupPlayers(int grouping, int level);
    // The same, unless that was done before. Returns whether it was.
    bool PrepareGroups(int grouping, int level);

    cFENavBar* mNavBar;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFEGridGroup* mGroupGrid;
    cFEGridGroup* mPlayerGrid;
    cFESpinGroup* mGroupingSpin;
    cFESpinGroup* mScrollSpin;
    cFESpinGroup* mLeagueSpin;
    cFETextList* mLeagueList;
    int mActiveList;
    int mTeamKeys[MAX_TEAMS];      // 0x158 the team of each row, -1 for none
    int mPlayers[MAX_ALL_PLAYERS]; // 0x1F8 the player of each row
    // 0x34C0
    cPlayerList<MAX_TEAM_PLAYERS> mTeamPlayers[kTeamLevelCount][MAX_TEAMS];
    // 0x16FC0
    cPlayerList<MAX_ALL_PLAYERS> mFreeAgents;
    // 0x1A2A0
    cPickListOf<int, MAX_POSITION_PLAYERS> mPositionPlayers[kTeamLevelCount][NUM_POSITION_ROWS];
    // 0x242A0
    cPlayerList<MAX_TEAM_PLAYERS> mLetterPlayers[kTeamLevelCount][NUM_LETTERS];
    // 0x30F60
    cTeamList<MAX_TEAMS> mTeams[kTeamLevelCount];
    int mFreeAgentRow; // 0x31240 the row after the teams
};

#endif
