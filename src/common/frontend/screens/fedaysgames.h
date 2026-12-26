// fedaysgames.h: DAYSGAMES, one of the menu screens. The factory (0x800BCF98) builds cFEDaysGames
// for that name.
#ifndef FEDAYSGAMES_H
#define FEDAYSGAMES_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEGroup;
class cFENavBar;
class cFENotifiedSimProg;
class cFEPopup;

// All games of one day of the franchise, to play or simulate.
class cFEDaysGames : public cFEMenuScreen {
public:
    cFEDaysGames(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);
    virtual ~cFEDaysGames() {}

    virtual void Init();
    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnGridMove(cFEGridGroup* grid);
    virtual void OnTopBarChange(int value, int value2);
    virtual void OnEndFrame();

    // The question what to do with the games can be left.
    static bool MayLeavePopup();
    void ShowDate();
    static void RestoreNavBar(cFEMenuScreen* owner);
    void UpdateNavBar();

    // Lists the games of the day at a level and selects the given row.
    void ShowGames(int row, int level);
    void FindGames(int level);
    void FillGrid(int level);
    void ShowGame(cFEGroup* row, unsigned int game, int level);
    void ShowTeam(cFEGroup* group, int side, unsigned int game, int level);
    // Shows or hides the date and its shadow.
    void SetDateVisible(bool visible);
    // Writes the day into the date and its shadow.
    void UpdateDate();
    void ClearGames();
    void PrepareSimulation();
    static void OnPlayAnswer(int choice, cFEMenuScreen* owner);
    static void OnPartOfYearOver();
    static void OnSimulationDone(int cancelled, int value);

private:
    enum {
        COMMAND_BACK,
        COMMAND_ASK,
        COMMAND_PLAY,
        COMMAND_SIMULATE,
        COMMAND_FIND_USER_GAME,
        COMMAND_SHOW_SCORE
    };
    enum { MAX_GAMES = 18 };

    int mGames[MAX_GAMES];
    int mGameCount;
    int mGoesToGame;  // to the user's game, once the days before it are played
    int mHasUserGame; // the user's club plays on that day
    cFEGridGroup* mGameGrid;
    cFENotifiedSimProg* mSimProg;
    cFEPopup* mPopup;
    cFENavBar* mNavBar;
    int mLevel;
};

#endif
