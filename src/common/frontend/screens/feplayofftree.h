// feplayofftree.h: PLAYOFFTREE, one of the menu screens. The factory (0x800BCF98) builds
// cFEPlayoffTree for that name.
#ifndef FEPLAYOFFTREE_H
#define FEPLAYOFFTREE_H

#include "common/database/season.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFETextList;

// The tree of the playoffs, up to the champion.
class cFEPlayoffTree : public cFEMenuScreen {
public:
    cFEPlayoffTree(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);
    virtual ~cFEPlayoffTree() {}

    virtual void SetEnabled(bool enabled);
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
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void OnGridMove(cFEGridGroup* grid);
    virtual void Unk230(int value, int value2);

    void ShowLevel(int round, int place, int league);
    void ShowLeague(int round, int place, int league);
    void ShowSeries(int round, int place, int league);
    static void OnRoundPlayed(int cancelled, int value);
    cFEGridGroup* GetRoundGrid(int round);
    cFEGridGroup* GetGrid();
    int FindFirstSeries(int league);

private:
    // What the buttons of the bar do.
    enum eCommand {
        COMMAND_BACK,
        COMMAND_SUMMARY,
        COMMAND_PLAY_ROUND,
        COMMAND_NEXT_ROUND
    };

    // The rounds of the playoffs. Only the major league and Single-A play the first one.
    enum eRound {
        ROUND_DIVISION,
        ROUND_LEAGUE,
        ROUND_WORLD_SERIES,
        ROUND_OVER
    };

    enum {
        MAX_SERIES = 12
    };

    int mRound;
    cFETextList* mRoundList;
    cFESpinGroup* mLeagueSpin;
    cFETextList* mLeagueList;
    cFENavBar* mNavBar;
    int mSeriesCount;
    cPlayoffSeries mSeries[MAX_SERIES];
};

#endif
