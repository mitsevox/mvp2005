// fechampions.h: CHAMPIONS, one of the menu screens. The factory (0x800BCF98) builds cFEChampions
// for that name.
#ifndef FECHAMPIONS_H
#define FECHAMPIONS_H

#include "common/frontend/fescreen.h"

class cFEShapeList;
class cFETextList;

// The winners of the playoff series, with their records. In progress.
class cFEChampions : public cFEMenuScreen {
public:
    cFEChampions(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);

    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnPrevious(int pad);
    virtual bool OnPreviousReleased(int pad);
    virtual bool OnNext(int pad);
    virtual bool OnNextReleased(int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void Unk230(int value, int value2);

    // Shows the winner of a playoff series.
    void ShowSeries(int series, int league);

private:
    cFESpinGroup* mSeriesSpin;
    cFETextList* mSeriesList;
    cFETextList* mTeamNames;
    cFEShapeList* mLogo;
};

#endif
