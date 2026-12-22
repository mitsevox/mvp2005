// feeditplayer.h: EDITPLAYER, one of the menu screens. The factory (0x800BCF98) builds
// cFEEditPlayer for that name.
#ifndef FEEDITPLAYER_H
#define FEEDITPLAYER_H

#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/screens/feplayergridscreen.h"

class cFEBatPitchInfo;

// What the lists of leagues and of clubs do when they change.
enum eEditPlayerCommand {
    EDIT_PLAYER_LEAGUE = PLAYER_GRID_NUM_COMMANDS,
    EDIT_PLAYER_TEAM
};

// The players of one club, or the free agents. The user picks one to edit.
class cFEEditPlayer : public cFEPlayerGridScreen {
public:
    cFEEditPlayer(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);

    virtual void Init();
    virtual void OnEnter();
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
    virtual void OnPlayerSelected();
    virtual void OnInfoClosed();
    virtual void OnInfoOpened();

    void ShowLeague(int league);

private:
    // Turns the lists to a club and shows its players.
    void ShowTeam(int league, unsigned int team) {
        mLeagueNames->SetIndex(league);
        mLeagues->Get("LOGO", true)->AsShapeList()->SetIndex(league);
        mTeamNames->SelectTeam(team, false);
        mTeamLogos->SelectTeam(team, false);
        OnNavBar(EDIT_PLAYER_LEAGUE, 0);
    }

    cFESpinGroup* mLeagues;         // 0x10EC
    cFESpinGroup* mTeams;           // 0x10F0
    cFETextList* mLeagueNames;      // 0x10F4
    cFETextList* mTeamNames;        // 0x10F8
    cFEShapeList* mTeamLogos;       // 0x10FC
    cFEBatPitchInfo* mBatPitchInfo; // 0x1100 the ratings of the selected player
};

#endif
