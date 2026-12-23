// feftodaysgame.h: FTODAYSGAME, one of the menu screens. The factory (0x800BCF98) builds
// cFEFTodaysGame for that name.
#ifndef FEFTODAYSGAME_H
#define FEFTODAYSGAME_H

#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEShape;
class cFEShapeList;

// The next game of the user's franchise team: both line-ups, both starting pitchers and what the
// game means.
class cFEFTodaysGame : public cFEMenuScreen {
public:
    cFEFTodaysGame(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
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
    virtual void Unk230(int value, int team);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual void GetNextScreen(char* name);

    static void Unk804A7284(int choice, int screen);
    void FindGame(int team);
    void ShowOpponent();
    void ShowPage(int page);
    void ShowOpponentTeam();
    void ShowStarter();
    void ShowMatchup();
    void ShowLineup(int lineup);

private:
    // The pages that left and right turn to. The last four are the opponent's lineups.
    enum ePage {
        PAGE_MATCHUP,
        PAGE_STARTER,
        PAGE_LINEUP_DH_VS_RIGHT,
        PAGE_LINEUP_VS_RIGHT,
        PAGE_LINEUP_DH_VS_LEFT,
        PAGE_LINEUP_VS_LEFT
    };
    // What the day has for the team.
    enum eGameKind { NO_GAME, TEAM_GAME, ALL_STAR_GAME };
    enum { MAX_GAMES_PLAYED = 50 };

    int mGame;                          // 0x134
    unsigned int mTeam;                 // 0x138 the user's
    unsigned int mOpponent;             // 0x13C
    int mRank;                          // 0x140 the user's team's, over all the parts of the game
    int mOpponentRank;                  // 0x144
    int mGamesPlayed[MAX_GAMES_PLAYED]; // 0x148 between the two teams this season
    int mPage;                          // 0x210
    int mLineup;                        // 0x214 LINEUP_*
    int mGameKind;                      // 0x218
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFEGridGroup* mLineupGrid;
    cFESpinGroup* mSpin;
    cFEGridGroup* mMatchupGrid;
    cFEShapeList* mUserTeamLogo;
    cFEShapeList* mWordmark;
    cFEShapeList* mColorBar;
    cFEShapeList* mGradient;
    cFEShape* mLargeFace;
    cFEShape* mFace;
    cFEGroup* mGameImpact;
    int mHasPlayed; // 0x248 whether the two teams have met this season
    int mRow;       // 0x24C the batter that the pointer was on last
};

#endif
