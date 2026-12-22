// fepsteamselect.h: PSTEAMSELECT, the choice of a club for a mode that needs only one. The
// factory builds it for that name (0x800BCF98), which gives the class its name.
#ifndef FEPSTEAMSELECT_H
#define FEPSTEAMSELECT_H

#include "common/database/databaseemailkinds.h"
#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEGroup;
class cFENavBar;
class cFEShapeList;
class cFESpinGroup;
class cFETextList;

// Shows a club with its logo, its ratings and its lineup, and the ratings of the batter that is
// selected.
class cFEPSTeamSelect : public cFEMenuScreen {
public:
    cFEPSTeamSelect(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);
    virtual ~cFEPSTeamSelect() {}

    virtual void OnEnter();
    virtual void OnExit();
    virtual void OnExited();
    virtual void OnNavBar(int command, int pad);
    virtual bool OnPrevious(int pad);
    virtual bool OnPreviousReleased(int pad);
    virtual bool OnNext(int pad);
    virtual bool OnNextReleased(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void OnGridMove(cFEGridGroup* grid);

private:
    void SelectTeam(unsigned int key);
    void SelectLeague(int league);
    void ShowTeam();
    void ShowBatter();
    static int GetHands(int lineup);
    void ShowRatings();

    cFENavBar* mNavBar;
    cFENavBar* mUnk138; // not used
    cFEGroup* mTeam;
    cFESpinGroup* mLeagueSpin;
    cFEGroup* mLogos;
    cFEGroup* mUnk148; // not used
    cFEGroup* mTeamNameGroup;
    cFESpinGroup* mTeamSpin;
    cFEGridGroup* mBatters;
    cFEGroup* mRatingsGroup;
    cFEShapeList* mLogo; // 0x15C these show the club
    int mUnk160;         // not used
    cFEShapeList* mWordmark;
    cFETextList* mTeamName;
    cFEShapeList* mColorBar;
    int mUnk170; // not used
    cFEShapeList* mGradient;
    DatabaseTeamRatings mRatings; // 0x178
    int mLineup;                  // 0x5D8 the kind of lineup that is shown; always 1
    unsigned int mTeamKey;        // 0x5DC
    cFEScreen* mProfilePopup;     // 0x5E0
};

#endif
