// fefplayorsimmulti.h: FPLAYORSIMMULTI, one of the menu screens. The factory (0x800BCF98) builds
// cFEFPlayOrSimMulti for that name.
#ifndef FEFPLAYORSIMMULTI_H
#define FEFPLAYORSIMMULTI_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFENotifiedSimProg;
class cFEPopup;

// One game of the day.
struct cGameChoice {
    int mGame;
    int mLevel;
    int mState;

    // What can be done with it: nothing any more, play or simulate it, or see the result.
    enum { GONE = -1, NONE, OPEN, OVER };
};

// The games that the four clubs of the user's organization have on a day: each one gets its own
// choice between playing and simulating.
class cFEFPlayOrSimMulti : public cFEMenuScreen {
public:
    cFEFPlayOrSimMulti(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer);

    virtual void Update();
    virtual void SetEnabled(bool enabled);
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
    virtual void OnBeginFrame();
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);

    void ShowNoGame(int row);
    void SetState(int state);

    static void OnSimulationStopped();
    void SimulateGame(int level);
    void ShowResults();
    void ShowResult(int row);
    void ShowDate();
    int CountGamesToPlay();
    void ShowStates();
    static void OnSkipAnswer(int choice, cFEMenuScreen* owner);
    static void OnPopupClosed(cFEMenuScreen* owner);
    void UpdateNavBar();
    bool AreAllGamesDone();
    int FindGameToPlay();
    static void OnSimulationDone(int cancelled, int value);
    void ListGames();
    void ClearGames();
    void ShowGames();
    void ShowGame(cFEGroup* cell, int game, int level);
    void ShowTeam(cFEGroup* group, int side, int game, int level);

private:
    enum { COMMAND_BACK, COMMAND_GO_ON, COMMAND_PICK, COMMAND_SHOW_SCORE };
    // What Update does for the choice the user has made.
    enum {
        STATE_IDLE,
        STATE_PLAY,
        STATE_SKIP_AND_PLAY, // first simulates the games before the picked one
        STATE_SIMULATE,
        STATE_SKIP_AND_SIMULATE,
        STATE_GAME_DONE,
        STATE_STOPPED, // the user has ended the simulation
        STATE_WAIT,   // until the season stops
        STATE_NEXT,
        STATE_PICKED // the game that the user picked is next
    };

    enum { MAX_GAMES = 8 };
    // Room for all the games of one level on a day.
    enum { MAX_LEVEL_GAMES = 63 };

    int mGameCount;
    int mUnk138;
    int mGamesToSkip; // before the picked one, or -1
    int mPlaysPicked;
    int mCurrent; // the game that is played or simulated
    int mPicked; // the one that the user picked
    cGameChoice mGames[MAX_GAMES];
    int mState;
    int mUnk1B0;
    int mLastDone;
    int mPointed; // the game that the pointer was on
    int mPad; // the controller that picked
    cFEGridGroup* mGameGrid;
    cFENotifiedSimProg* mSimProg;
    cFENavBar* mNavBar;
    cFEPopup* mPopup;
    int mOldLevel; // the level that was picked before
};

#endif
