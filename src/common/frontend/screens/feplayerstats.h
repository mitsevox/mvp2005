// feplayerstats.h: PLAYERSTATS, one of the menu screens. The factory (0x800BCF98) builds
// cFEPlayerStats for that name.
#ifndef FEPLAYERSTATS_H
#define FEPLAYERSTATS_H

#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fescreen.h"

class cFEBatPitchStats;
class cFEGridGroup;
class cFENavBar;
class cFEShapeList;
class cFETextList;

// The statistics of the players of a team, sorted by any column. A page shows them against
// left-handers, against right-handers or against all, for one of two years.
class cFEPlayerStats : public cFEMenuScreen {
public:
    // The commands of the buttons.
    enum eCommand {
        COMMAND_BACK,
        COMMAND_SORT,          // sorts by the selected column
        COMMAND_SHOW_PLAYER,   // opens and closes the player information bar
        COMMAND_NEXT_PAGE
    };

    // Which statistics: the stamp says it.
    enum eKind { KIND_BATTING, KIND_PITCHING, KIND_FIELDING, KIND_BASERUNNING };
    // The time that a page is for. Once the playoffs are on, they and the regular season take the
    // place of this year and last year.
    enum eYear { YEAR_THIS, YEAR_LAST, YEAR_PLAYOFFS, YEAR_REGULAR_SEASON };
    enum {
        PAGES_PER_YEAR = 3,
        NUM_PAGES = 6,
        MAX_ROWS = 29,          // with the row of the headings
        MAX_PLAYOFF_TEAMS = 24  // of one level
    };

    cFEPlayerStats(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);
    virtual ~cFEPlayerStats() {}

    virtual void Init();
    virtual void OnEnter();
    virtual void OnExit();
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
    virtual void OnGridMove(cFEGridGroup* grid);
    virtual void OnEndFrame();
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);
    virtual bool OnRightClick(cFEElement* element, int cell, int row, int column);

    void SortBySelected();
    void ShowNextStats();
    static int GetSplit(int page);
    static int GetStatSet(int level, int year);

    // Gives the teams of the chosen league to the choice of the team.
    void OnLeagueChanged();
    // Writes which statistics are shown.
    void UpdateTitle();
    // Lists the players of the chosen team and sorts them as before.
    void OnTeamChanged();
    // Lists the players and their statistics.
    void UpdateList(int isNewList);
    // Sorts the players by the given column.
    void SortByColumn(int column);
    // Shows the selected player in the panel.
    void ShowSelectedPlayer();
    void SkipMissingPages();
    void GoBack();
    void TogglePlayerInfo();
    static bool IsThisYear(int level, int year);
    static int GetYear(int page);
    static unsigned short* FormatTitle(unsigned short* text, int kind, int page);
    static unsigned short* FormatYear(unsigned short* text, int year);
    // Whether the statistics of this kind are a pitcher's.
    static int IsPitching(int kind) { return kind == KIND_PITCHING; }
    static unsigned short* FormatSplit(unsigned short* text, int kind, int split);

private:
    void UpdateNavBar();
    // Lists the teams that a level's playoffs started with and returns how many there are.
    int ListPlayoffTeams(unsigned int* teams, int level);
    bool IsTeamListed(const unsigned int* teams, int count, unsigned int team);
    static int FindPlayer(const unsigned int* players, int count, unsigned int player);

    cFEGridGroup* mCell;
    cFESpinGroup* mTeamSpin;
    cFEShapeList* mTeamLogos;
    cFETextList* mTeamNames;
    cFESpinGroup* mLeagueSpin;
    cFETextList* mLeagueList;
    cFEScreen* mTeamPlayerInfo;  // looked up, but nothing uses it
    cFEBatPitchStats* mBatPitchStats;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFENavBar* mNavBar;
    bool mHasTwoYears;           // 0x15C the majors of a franchise
    bool mIsFranchise;           // 0x160
    int mKind;                   // 0x164 an eKind
    int mPlayers[MAX_ROWS];      // 0x168 the player of each row
    int mStatLevel;              // 0x1DC the level that the statistics are read for
    int mSortedColumn;           // 0x1E0
    int mIsUsualOrder;           // 0x1E4 the order that the column has first, not the reverse
    int mStatsPage;              // 0x1E8
};

#endif
