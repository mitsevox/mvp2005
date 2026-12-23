// fecareerstats.h: CAREERSTATS, one of the menu screens. The factory (0x800BCF98) builds
// cFECareerStats for that name.
#ifndef FECAREERSTATS_H
#define FECAREERSTATS_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFEPlayerInfoBar;
class cFETextList;

// The career statistics of the players, sorted by the one that the user picks. In progress.
class cFECareerStats : public cFEMenuScreen {
public:
    cFECareerStats(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);
    virtual ~cFECareerStats() {}

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnButton3(int pad);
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
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual bool Unk258(cFEElement* element, int row, int column, int value);

    void SetActiveList(int list);
    void Refresh(int sort, int row, int column);
    void Unk80506E70();
    bool Unk80507CC8();
    int GetOtherList(int list);
    void Unk80507FB8();

    // Lights the list in use.
    void LightActiveList();
    // Sorts the players by the given statistic.
    void Sort(int sort, int row, int column);
    bool HasPlayer1();
    bool HasPlayer2();
    void UpdateNavBar();
    // Puts the player information bar away and shows the scroll buttons of the list in use.
    void HidePlayerInfo();
    void Unk80507DD0();
    cFEGridGroup* GetActiveGrid();
    int GetColumnOfStat(int stat);

private:
    cFENavBar* mNavBar;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFEGridGroup* mSortGrid;
    cFEGridGroup* mPlayerGrid;
    cFESpinGroup* mSortSpin;
    cFESpinGroup* mScrollSpin;
    cFESpinGroup* mLeagueSpin;
    cFETextList* mLeagueList;
    int mActiveList;
    char mPad158[0x310EC]; // Not read yet.
};

#endif
