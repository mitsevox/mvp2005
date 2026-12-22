// fedaysgames.h: DAYSGAMES, one of the menu screens. The factory (0x800BCF98) builds cFEDaysGames
// for that name.
#ifndef FEDAYSGAMES_H
#define FEDAYSGAMES_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;
class cFENavBar;
class cFENotifiedSimProg;
class cFEPopup;

// All games of one day of the franchise, to play or simulate. In progress.
class cFEDaysGames : public cFEMenuScreen {
public:
    cFEDaysGames(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);
    virtual ~cFEDaysGames() {}

    virtual void Init();
    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnGridMove(cFEGridGroup* grid);
    virtual void Unk230(int value, int value2);
    virtual void Unk240();

    bool Unk80450C44();
    void ShowDate();
    void RestoreNavBar();
    void UpdateNavBar();

    // Lists the games of a schedule and selects the given row.
    void ShowGames(int schedule, int row);
    // Shows or hides the date and its shadow.
    void SetDateVisible(bool visible);
    // Writes the day into the date and its shadow.
    void UpdateDate();
    void ClearGames();
    void PrepareSimulation();
    static void OnSimulationDone(int cancelled, int value);

private:
    int mGames[18];
    int mGameCount;
    int mUnk180;
    int mUnk184;
    cFEGridGroup* mGameGrid;
    cFENotifiedSimProg* mSimProg;
    cFEPopup* mPopup;
    cFENavBar* mNavBar;
    int mSchedule;
};

#endif
