// feplayerstats.h: PLAYERSTATS, one of the menu screens. The factory (0x800BCF98) builds
// cFEPlayerStats for that name.
#ifndef FEPLAYERSTATS_H
#define FEPLAYERSTATS_H

#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEShapeList;
class cFETextList;

// The statistics of the players of a team or a league. In progress.
class cFEPlayerStats : public cFEMenuScreen {
public:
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
    virtual void Unk240();
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual bool Unk258(cFEElement* element, int row, int column, int value);

    void SortBySelected();
    void ShowNextStats();
    static int GetStatsPeriod(int page);
    static int Unk8050544C(int kind, int row);

    // Gives the teams of the chosen league to the choice of the team.
    void OnLeagueChanged();
    // Writes which statistics are shown.
    void UpdateTitle();
    // Lists the players of the chosen team and sorts them as before.
    void OnTeamChanged();
    // Lists the players and their statistics.
    void UpdateList(int keepRow);
    // Sorts the players by the given column.
    void SortByColumn(int column);
    // Shows the selected player in the panel.
    void ShowSelectedPlayer();
    void Unk80504D88();
    void GoBack();
    void Unk80504F14();
    static int Unk80505400(int kind, int row);
    static void Unk80505288(unsigned short* text, int unk, int page);

private:
    cFEGridGroup* mCell;
    cFESpinGroup* mTeamSpin;
    cFEShapeList* mTeamLogos;
    cFETextList* mTeamNames;
    cFESpinGroup* mLeagueSpin;
    cFETextList* mLeagueList;
    char mPad14C[0x4]; // Not read yet.
    cFEScreen* mBatPitchStats;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFENavBar* mNavBar;
    char mPad15C[0x8]; // Not read yet.
    int mUnk164;
    char mPad168[0x74]; // Not read yet.
    int mUnk1DC;
    int mUnk1E0;
    int mUnk1E4;
    int mStatsPage;
};

#endif
