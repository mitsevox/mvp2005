// feftopbar.h: FTOPBAR, one of the menu screens. The factory (0x800BCF98) builds cFEFTopBar for
// that name.
#ifndef FEFTOPBAR_H
#define FEFTOPBAR_H

#include "common/frontend/fescreen.h"

class cFEShapeList;
class cFETextList;

// The bar at the top of the franchise screens: the team's name and logo, and the league when there
// is one to choose. In progress.
class cFEFTopBar : public cFEMenuScreen {
public:
    cFEFTopBar(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
               int layer);
    virtual ~cFEFTopBar() {}

    virtual void Init();
    virtual void SetVisible(bool visible);
    virtual void OnEnter();
    virtual bool OnPrevious2(int pad);
    virtual bool OnPrevious2Released(int pad);
    virtual bool OnNext2(int pad);
    virtual bool OnNext2Released(int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);

    void LockLeague(bool locked);

    // Shows the team of the franchise on the given bar, when that is visible.
    void ShowTeam();
    // Tells the screens that another league was chosen.
    void OnLeagueChanged();

private:
    cFETextList* mTeamName;
    cFETextList* mTeamNameShadow;
    cFEShapeList* mTeamLogo;
    bool mHasLeague;
    cFESpinGroup* mLeagueSpin;
    cFETextList* mLeagueList;
};

#endif
