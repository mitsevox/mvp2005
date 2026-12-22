// feingametuning.h: INGAMETUNING, the sliders that make the game easier or harder. The factory
// builds it for that name (0x800BCF98), which gives the class its name.
#ifndef FEINGAMETUNING_H
#define FEINGAMETUNING_H

#include "common/frontend/fescreen.h"

class cFENavBar;
class cFEPopup;

// Which sliders it shows is chosen in INGAMETUNINGSEL. The player who paused the game sets them
// for their own side.
class cFEIngameTuning : public cFEMenuScreen {
public:
    cFEIngameTuning(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);

    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnButton4(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnAccept(int pad);
    virtual void SetEnabled(bool enabled);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);

private:
    static void OnLeaveAnswer(int choice, cFEMenuScreen* owner);
    static bool MayLeave();
    void StoreSliders();
    void FillSliders();
    void ShowTitle();

    // The kinds of sliders, in the order of the lines of INGAMETUNINGSEL.
    enum { PAGE_PITCHING, PAGE_BATTING, PAGE_FIELDING, PAGE_BASE_RUNNING, PAGE_INJURIES };

    enum { MAX_SLIDERS = 14 };

    cFEGridGroup* mSliders;
    cFENavBar* mNavBar;
    cFEPopup* mPopup;
    int mIsChanged;
    int mPage;
    int mTunings[MAX_SLIDERS]; // the setting of every row
};

#endif
