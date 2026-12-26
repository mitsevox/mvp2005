// fefteamgoals.h: FTEAMGOALS, one of the menu screens. The factory (0x800BCF98) builds
// cFEFTeamGoals for that name.
#ifndef FEFTEAMGOALS_H
#define FEFTEAMGOALS_H

#include "common/database/databaseemailkinds.h"
#include "common/database/seasoncalendar.h"
#include "common/frontend/fescreen.h"

class cFEShapeList;
class cFETextList;

// The goals that a franchise sets for its team and the farm teams under it: rivals, budget, a bar
// for the season and one for the month. In progress.
class cFEFTeamGoals : public cFEMenuScreen {
public:
    cFEFTeamGoals(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);

    virtual void Init();
    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual void OnExit();
    virtual void OnExited();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void OnTopBarChange(int value, int value2);
    virtual bool OnClick(cFEElement* element);
    virtual void GetNextScreen(char* name);

    // What the screen can show.
    enum ePage {
        PAGE_NONE,
        PAGE_ORGANIZATION, // the four teams of a club, to choose one or to look at the own ones
        PAGE_NEW_SEASON,
        PAGE_MONTH,
        PAGE_SEASON_END,
        PAGE_PLAYOFFS_END,
        PAGE_CHOICE, // the goals of the team that is about to be taken
        PAGE_JOB
    };

    void HideLeftBar();
    void SelectTeamShapes(int team);
    void HideBars();
    static void OnGoalsAccepted(int choice, cFEMenuScreen* screen);

    // Shows the goals of the chosen team.
    void ShowTeam();
    void ShowPage(int page);
    void ShowParts();
    void ShowOrganization();
    void HideLevels();
    void ShowNextButton(const unsigned short* text);
    void ShowForChoice();
    void AskAboutJob();
    void ShowForNewSeason();
    void ShowForMonth();
    void ShowForSeasonEnd();
    void ShowForPlayoffsEnd();
    void ShowForNewJob();
    void ShowTitle(int page);
    void ShowLevelTeams(unsigned int team);
    void ShowLevelRatings();
    void ShowMoney();
    void ShowGoals();
    void ShowRivals();
    void ShowMonth();
    void ShowPlayoffs();
    void ShowStandings();
    void ShowYear();
    int FindTeamAtLevel(int level, int organization);
    void StartChoice();
    static void OnJobAnswer(int choice, cFEMenuScreen* owner);
    static void OnRefuseAnswer(int choice, cFEMenuScreen* owner);
    static void OnWaitOver(cFEMenuScreen* screen);
    static void OnBackWaitDone(cFEMenuScreen* screen);
    // The messages and questions of the screen have to be answered with their buttons.
    static bool MayNotLeave() { return false; }

private:
    // The bar on the left for the club's team at one level.
    struct LevelBar {
        int mTeam;
        int mLevel;
        cFEGroup* mBar;
        cFETextList* mTeamName;
        cFEShapeList* mTeamLogo;
        cFEShapeList* mRivals[3]; // only the major league team has rivals
        cFEShapeList* mTeamColour;
        cFEShapeList* mGradient;
    };

    bool mHidesTopBar;
    bool mHidesTicker;
    bool mHasButtons; // to accept or decline
    bool mCanGoBack;
    bool mCanAccept;
    int mUnk148; // the team list of the left bar is in use
    bool mCanChangeTeam;
    int mOffersJobs;    // whether the manager looks for a job after this
    int mAsksAboutJob;  // whether the user is asked to take the job
    int mCanBeFired;    // whether the owner may fire the manager after this
    int mShowsMonth;    // the bar on the left shows how the month went
    int mChangesBudget; // whether the owner changes the budget after this
    bool mHidesGoals;
    char mPad168[0x4]; // Not read yet.
    int mFirstPage;    // an ePage
    int mOrganization; // the user's organization before the choice
    int mPage;         // an ePage
    int mTeam;         // the place of the team in the team list
    int mLevel;        // the level that is shown
    cFEGroup* mBar;    // the bar on the left in use
    LevelBar mLevels[kTeamLevelCount];
    cFEShapeList* mTeamLogo;
    cFEShapeList* mTeamColour;
    cFEShapeList* mGradient;
    DatabaseTeamRatings mRatings[kTeamLevelCount];
};

#endif
