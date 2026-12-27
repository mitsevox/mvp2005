// fepanelscreen.h: what the menu screens with panels are built on. It has no name in the game's
// data; ours is recorded in evidence.tsv.
#ifndef FEPANELSCREEN_H
#define FEPANELSCREEN_H

#include "common/frontend/fepanel.h"

class cFEPlayerInfoBar;
class cFEControllerSelect;
class cFEUserProfPopup;

// A screen on which users go through panels. The screens built on this say whether there is one set
// of panels or one for each side of a game.
class cFEPanelScreen : public cFEMenuScreen {
public:
    cFEPanelScreen(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);
    virtual ~cFEPanelScreen() {}

    virtual void Init();
    virtual void OnEnter();
    // What moves the selection goes to the panel of the controller, if it has one.
    virtual bool OnUp(int pad)
    {
        if (HasPanel(pad))
            return GetPanel(pad)->OnUp(pad);
        return false;
    }
    virtual bool OnUpReleased(int pad)
    {
        if (HasPanel(pad))
            return GetPanel(pad)->OnUpReleased(pad);
        return false;
    }
    virtual bool OnDown(int pad)
    {
        if (HasPanel(pad))
            return GetPanel(pad)->OnDown(pad);
        return false;
    }
    virtual bool OnDownReleased(int pad)
    {
        if (HasPanel(pad))
            return GetPanel(pad)->OnDownReleased(pad);
        return false;
    }
    virtual bool OnLeft(int pad)
    {
        if (HasPanel(pad))
            return GetPanel(pad)->OnLeft(pad);
        return false;
    }
    virtual bool OnLeftReleased(int pad)
    {
        if (HasPanel(pad))
            return GetPanel(pad)->OnLeftReleased(pad);
        return false;
    }
    virtual bool OnRight(int pad)
    {
        if (HasPanel(pad))
            return GetPanel(pad)->OnRight(pad);
        return false;
    }
    virtual bool OnRightReleased(int pad)
    {
        if (HasPanel(pad))
            return GetPanel(pad)->OnRightReleased(pad);
        return false;
    }
    virtual bool OnPrevious(int pad)
    {
        if (HasPanel(pad))
            return GetPanel(pad)->OnPrevious(pad);
        return false;
    }
    virtual bool OnPreviousReleased(int pad)
    {
        if (HasPanel(pad))
            return GetPanel(pad)->OnPreviousReleased(pad);
        return false;
    }
    virtual bool OnNext(int pad)
    {
        if (HasPanel(pad))
            return GetPanel(pad)->OnNext(pad);
        return false;
    }
    virtual bool OnNextReleased(int pad)
    {
        if (HasPanel(pad))
            return GetPanel(pad)->OnNextReleased(pad);
        return false;
    }
    virtual bool OnPrevious2(int pad)
    {
        if (HasPanel(pad))
            return GetPanel(pad)->OnPrevious2(pad);
        return false;
    }
    virtual bool OnPrevious2Released(int pad)
    {
        if (HasPanel(pad))
            return GetPanel(pad)->OnPrevious2Released(pad);
        return false;
    }
    virtual bool OnNext2(int pad)
    {
        if (HasPanel(pad))
            return GetPanel(pad)->OnNext2(pad);
        return false;
    }
    virtual bool OnNext2Released(int pad)
    {
        if (HasPanel(pad))
            return GetPanel(pad)->OnNext2Released(pad);
        return false;
    }
    virtual bool OnAutoAdvance(int pad)
    {
        if (HasPanel(pad))
            return GetPanel(pad)->OnAutoAdvance(pad);
        return false;
    }

    // The bar at the bottom has these buttons.
    virtual bool OnAccept(int pad) { return false; }
    virtual bool OnBack(int pad) { return false; }
    virtual bool OnButton2(int pad) { return false; }
    virtual bool OnButton3(int pad) { return false; }
    virtual bool OnButton4(int pad) { return false; }

    // The panel the user of a controller is at.
    virtual cFEPanel* GetPanel(int pad) = 0;
    virtual void OnCancel() = 0;
    virtual void OnConfirm() = 0;
    virtual void OnExtraClosed(int id, int isHome, bool confirmed) = 0;
    // Whether the user of a controller plays on one of the sides.
    virtual int HasPanel(int pad) = 0;
    virtual void OnControllersStored() { mControllersStored = 1; }
    // Gives the panels the controllers of the two sides.
    virtual void UpdateControllers() = 0;
    virtual int AreControllersStored() { return mControllersStored; }
    // The game takes the controllers of the two sides.
    virtual void StoreControllers();

protected:
    cFEControllerSelect* mControllerSelect;
    cFEPlayerInfoBar* mPlayerInfoBar;
    cFEUserProfPopup* mProfilePopup;
    int mControllersStored;
};

#endif
