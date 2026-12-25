// feplayerinfobar.h: the bar with the details of one or two players that many menu screens show at
// the bottom. The factory builds it for "PLAYERINFOBAR" (0x800BCF98), which gives the class its
// name; the rest is ours (evidence.tsv).
#ifndef FEPLAYERINFOBAR_H
#define FEPLAYERINFOBAR_H

#include "common/frontend/fescreen.h"

class cBackend;
class cDatabaseTableManager;
class cFEPanel;

// Shows one or two players side by side: who each is, and a page of statistics, ratings or his
// contract that the user turns. One of the sides is selected, and the buttons of a screen that
// hands them on to the bar work on that side. On a screen where two users go through panels each
// has a side of their own.
class cFEPlayerInfoBar : public cFEMenuScreen {
public:
    // Called when the bar is closed with its button.
    typedef void (*CloseFunction)();

    enum {
        SIDE_LEFT,
        SIDE_RIGHT,
        SIDE_NONE,
        NUM_SIDES = 2,
        NO_SIDE = 5,
        PAD_ANY = -1,
        PAD_OWNER = -99 // the controller that the front end's settings name
    };

    cFEPlayerInfoBar(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);
    virtual ~cFEPlayerInfoBar() {}

    virtual void Init();
    virtual void Update();
    virtual void OnExit();
    virtual bool OnButton3(int pad);
    virtual bool OnButton4(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnPrevious(int pad);
    virtual bool OnPreviousReleased(int pad);
    virtual bool OnNext(int pad);
    virtual bool OnNextReleased(int pad);
    virtual void Unk238();
    virtual void Unk240();
    virtual bool Unk248(cFEElement* element);
    virtual bool Unk258(cFEElement* element, int cell, int row, int column);

    // Selects a side. With panels, nothing happens without the second value when no light changes.
    virtual void SelectSide(int side, bool always);
    virtual int GetSelectedSide();
    // The players on the two sides, 0 for none.
    virtual unsigned int GetPlayer1() { return mPlayer1; }
    virtual unsigned int GetPlayer2() { return mPlayer2; }
    virtual void ShowArrows(int side, bool visible);
    virtual void ShowHappiness(int side, bool visible);
    // Whether the titles of the pages stay dark on the selected side too.
    virtual void SetTitlesDark(bool dark) { mTitlesDark = dark; }
    // The panel whose player a side shows.
    virtual void SetPanel(cFEPanel* panel, int side);

    // Opens the bar with a player on each side, 0 for none. set is a DatabaseStatSet.
    void ShowPlayers(unsigned int player1, unsigned int player2, bool takesButtons, int set,
                     CloseFunction onClose, int unused, bool showArrows, bool picksSide,
                     bool showHappiness, bool keepsStatSet);
    // Opens the bar with players of a running game, each with the club he plays for. Without a
    // player the side is NO_SIDE.
    void ShowGamePlayers(cBackend* game, int side1, int player1, int side2, int player2,
                         bool takesButtons, int set, CloseFunction onClose, int unused,
                         bool showArrows, bool picksSide, bool unused2, bool keepsStatSet,
                         bool hideFade);
    // Change one side and leave the rest as it is.
    void SetPlayer1(unsigned int player) {
        ShowPlayers(player, mPlayer2, mTakesButtons, mStatSet, mOnClose, 0, mShowArrows,
                    mPicksSide, mShowHappiness, mKeepsStatSet);
    }
    void SetPlayer2(unsigned int player) {
        ShowPlayers(mPlayer1, player, mTakesButtons, mStatSet, mOnClose, 0, mShowArrows,
                    mPicksSide, mShowHappiness, mKeepsStatSet);
    }

    // The controller of the user whose player it shows.
    void SetController(int pad) { mController = pad; }
    // Turns to the page with this title, for the pitchers and for the others. 0 is the left side.
    void SetPage(int side, int title);
    // Writes the scout's report on a player into a side of the bar, or into a screen's own group.
    static void ShowScouting(cFEGroup* side, unsigned int player);

private:
    // Whether the bar belongs to the panels of two users.
    bool HasPanels() const {
        if (mPanels[SIDE_LEFT] || mPanels[SIDE_RIGHT])
            return true;
        return false;
    }
    void DarkenTitles();
    void FillPageLists();
    void ShowSides();
    int GetTeamSide(cFEGroup* side);
    void ShowPlayer(cFEGroup* side, unsigned int player, int set);

    void ShowPitcher(cFEGroup* side, unsigned int player, int set);
    void ShowPitchingStats(cFEGroup* side, unsigned int player, int set);
    void ShowPitchingRatings(cFEGroup* side, unsigned int player);
    void ShowContract(cFEGroup* side, unsigned int player);
    void ShowPitchingCareer(cFEGroup* side, unsigned int player);

    void ShowBatter(cFEGroup* side, unsigned int player, int set);
    void ShowBattingStats(cFEGroup* side, unsigned int player, int set);
    void ShowBattingRatings(cFEGroup* side, unsigned int player);
    void ShowBattingCharts(cFEGroup* side, unsigned int player);
    void ShowOtherRatings(cFEGroup* side, unsigned int player);
    void ShowHotZones(unsigned int player, cFEGroup* side, cFEGroup* zones, int split);
    void ShowBattingCareer(cFEGroup* side, unsigned int player);

    cFEGroup* FindSide(int pad, int* side);
    bool CanSeeContract(unsigned int player);
    cFEGroup* GetSelectedGroup();
    int IsPitcherOn(int side);
    void ShowPages();
    void ShowPage(cFEGroup* side, unsigned int player);
    void PauseMovie(bool pause);
    bool IsPadAllowed(int pad);
    static void ShowFace(cFEShape* shape, unsigned int player);
    static void FormatMood(unsigned int player, unsigned short* text);

    bool mTakesButtons;    // 0x134 a button closes the bar
    bool mShowArrows;      // 0x138 up and down go to the next player, and arrows say so
    bool mPicksSide;       // 0x13C the user picks a side with left and right
    bool mKeepsMovie;      // 0x140 the movie behind the bar was paused before the bar came up
    bool mWasShown;        // 0x144
    bool mShowHappiness;   // 0x148
    bool mKeepsStatSet;    // 0x14C this year stays the one of the majors for a minor leaguer
    bool mTitlesDark;      // 0x150
    int mPages[NUM_SIDES]; // 0x154 the page of each side and
    int mPitchers[NUM_SIDES]; // 0x15C whether it had a pitcher, before the buttons are handled
    unsigned int mPlayer1; // 0x164
    unsigned int mPlayer2; // 0x168
    int mStatSet;          // 0x16C
    CloseFunction mOnClose; // 0x170
    int mBatterPage;       // 0x174 the page that the batters' list was on, with mPages
    cBackend* mGame;       // 0x178 the game that is on, once a player is in it
    int mTeamSide1;        // 0x17C which club of the game each is with
    int mTeamSide2;        // 0x180
    int mSelectedSide;     // 0x184
    cFEPanel* mPanels[NUM_SIDES]; // 0x188
    bool mArrowsShown[NUM_SIDES]; // 0x190
    int mController;       // 0x198 of the user it belongs to
};

#endif
