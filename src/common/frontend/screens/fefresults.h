// fefresults.h: FRESULTS, one of the menu screens. The factory (0x800BCF98) builds cFEFResults for
// that name.
#ifndef FEFRESULTS_H
#define FEFRESULTS_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFEShapeList;
class cFENotifiedSimProg;
class cFETextList;

// The result of the user's game after it was played or simulated.
class cFEFResults : public cFEMenuScreen {
public:
    cFEFResults(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                int layer);

    virtual void Init();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnAccept(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);

    // Who FindPitcher looks for.
    enum { DECISION_WIN, DECISION_LOSS, DECISION_SAVE };

    static void OnSimulationDone(int cancelled, int value);
    void ShowScore();
    unsigned int FindPitcher(int side, int decision);
    int DidWin(int side);
    void ShowPitchers(int side);
    void ShowResult();

private:
    unsigned int mTeam; // the user's club, or the all-star team of its league
    int mGame;          // its place in the season's schedule
    cFETextList* mHomeTeamNames;
    cFETextList* mAwayTeamNames;
    cFEShapeList* mHomeLogos;
    cFEShapeList* mAwayLogos;
    cFEShapeList* mHomeStripes;
    cFEShapeList* mAwayStripes;
    cFEGridGroup* mResultsOption;
    cFENotifiedSimProg* mSimProg;
};

#endif
