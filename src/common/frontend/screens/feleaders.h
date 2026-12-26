// feleaders.h: LEADERS, one of the menu screens. The factory (0x800BCF98) builds cFELeaders for
// that name.
#ifndef FELEADERS_H
#define FELEADERS_H

#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFETextList;

// The statistics, by their column behind the player's name.
enum eBattingLeaders {
    LEADERS_AVERAGE,
    LEADERS_HOME_RUNS,
    LEADERS_RUNS_BATTED_IN,
    LEADERS_STEALS,
    LEADERS_RUNS,
    LEADERS_HITS,
    LEADERS_DOUBLES,
    LEADERS_TRIPLES,
    LEADERS_WALKS,
    LEADERS_ON_BASE,
    LEADERS_TOTAL_BASES,
    LEADERS_SLUGGING,
    NUM_BATTING_LEADERS
};
enum ePitchingLeaders {
    LEADERS_EARNED_RUN_AVERAGE,
    LEADERS_WINS,
    LEADERS_SAVES,
    LEADERS_OPPONENT_AVERAGE,
    LEADERS_STRIKEOUTS,
    LEADERS_WALKS_ALLOWED,
    LEADERS_COMPLETE_GAMES,
    LEADERS_SHUTOUTS,
    LEADERS_INNINGS,
    NUM_PITCHING_LEADERS
};

// The players who lead a league in one statistic.
class cFELeaders : public cFEMenuScreen {
public:
    // The commands of the buttons.
    enum eCommand {
        COMMAND_BACK,
        COMMAND_LIST,        // lists the leaders in the selected column
        COMMAND_PLAYER_INFO, // opens and closes the player information bar
        COMMAND_YEAR         // changes between this year and last year
    };

    cFELeaders(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
               int layer);
    virtual ~cFELeaders() {}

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
    virtual bool OnPrevious(int pad);
    virtual bool OnPreviousReleased(int pad);
    virtual bool OnNext(int pad);
    virtual bool OnNextReleased(int pad);
    virtual bool OnPrevious2(int pad);
    virtual bool OnPrevious2Released(int pad);
    virtual bool OnNext2(int pad);
    virtual bool OnNext2Released(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnEndFrame();
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);
    virtual bool OnRightClick(cFEElement* element, int cell, int row, int column);

    void ShowSelected(bool reversed);
    // reversed puts the worst players first.
    void ShowLeaders(int column, bool reversed);
    static int GetLeague(int listed);
    static int GetLevel(int listed);
    static unsigned int GetTeamSet(int listed);
    bool IsLeague(int league, int listed);

private:
    enum { MODE_NONE, MODE_TOURNAMENT, MODE_FRANCHISE };
    enum { STATS_BATTING, STATS_PITCHING };
    enum { MAX_LEADERS = 30 };
    // The entries of the list of leagues that come after the leagues.
    enum {
        LISTED_MAJORS = 10,
        LISTED_SPRING_1, // the two halves of the majors in spring training
        LISTED_SPRING_2,
        NUM_LISTED
    };

    void ShowHeadings();
    void GetOrganizationName(unsigned short* text, unsigned int team);
    void GetTeamAbbreviation(char* text, unsigned int team);
    void ListTeams();
    void FindLeaders(int stat, bool reversed);
    void ShowBatting();
    void ShowPitching();
    bool HasGames(int listed);
    void TogglePlayerInfo();

    int mMode;
    int mStatKind;
    int mListedLeague; // an eLeague or one of the entries after them
    int mFirstStatColumn;
    int mTeamCount;
    int mStat;
    int mStatSet; // a DatabaseStatSet
    cFESpinGroup* mCategorySpin;
    cFESpinGroup* mLeagueSpin;
    cFETextList* mStatList;
    cFETextList* mLeagueList;
    cFEGridGroup* mGrid;
    cFENavBar* mNavBar;
    int mPlayerCount;
    int mLevel;
    int mPreviousLevel;
    cFEPlayerInfoBar* mPlayerInfoBar;
    unsigned short mPlayoffsText[20];
    unsigned short mSeasonText[20];
    unsigned short mThisYearText[20];
    unsigned short mLastYearText[20];
    unsigned short* mOtherYear[2]; // what the button that changes the year says
    unsigned int mPlayers[MAX_LEADERS];
    int mTeams[24];
    int mMajorTeams[34];
    int mMajorTeamCount;
};

#endif
