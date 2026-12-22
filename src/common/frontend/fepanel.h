// fepanel.h: the panels that a menu screen shows one after the other for each of two users.
#ifndef FEPANEL_H
#define FEPANEL_H

#include "common/frontend/fescreen.h"

class cFEPlayerInfoBar;

// What the buttons of the bar at the bottom ask a screen with panels to do. The panels have
// commands of their own from 0 up.
enum ePanelCommand {
    PANEL_COMMAND_PLAYER_INFO = -5, // shows the details of the selected player or hides them
    PANEL_COMMAND_PROFILE,
    PANEL_COMMAND_LEFT, // not a button: the controller of a side went away
    PANEL_COMMAND_BACK,
    PANEL_COMMAND_FORWARD
};

// One step of a screen that each user goes through alone, such as the team, the difficulty or the
// jersey. The panel uses the layout of the screen it is on.
class cFEPanel : public cFEMenuScreen {
public:
    cFEPanel(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
             int layer);
    virtual ~cFEPanel();

    virtual int HasNoArrangements() { return 1; }

    // Puts the panel on the home side of a screen or on the other, for a team.
    virtual void Attach(cFEScreen* screen, int isHome, unsigned int team);
    // The user goes back to the panel before this one, or on to the next one.
    virtual void CloseBack();
    virtual void CloseForward();
    virtual void Open();
    // The whole screen is left, with or without what was chosen.
    virtual void Confirm();
    virtual void Cancel();
    // The bar with the details of a player is up, or goes away.
    virtual void OnPlayerInfoShown() { mShowsPlayerInfo = 1; }
    virtual void OnPlayerInfoHidden() { mShowsPlayerInfo = 0; }
    // The player the bar shows, and how many its arrows can go through.
    virtual int GetPlayerCount() { return 0; }
    virtual unsigned int GetPlayer() { return 0; }
    virtual unsigned int SelectNextPlayer() { return 0; }
    virtual unsigned int SelectPreviousPlayer() { return 0; }
    // The user has gone through all the panels, or wants to change something after all.
    virtual void SetReady() { mIsReady = 1; }
    virtual void ClearReady() { mIsReady = 0; }
    // The extra panel in front of this one was closed.
    virtual void Refresh() {}
    virtual void SetController(int pad) { mController = pad; }
    // Only for extra panels, which open in front of the others.
    virtual void OpenExtra() {}
    virtual void CloseExtra() {}
    virtual int IsExtraDone() { return 0; }

    int IsHome() const { return mIsHome; }
    int IsAllowed() const { return mIsAllowed; }
    int GetResult() const { return mResult; }
    unsigned int GetTeam() const { return mTeam; }
    void SetTeam(unsigned int team) { mTeam = team; }

protected:
    int mIsAllowed; // 0 while what shows is locked
    int mController; // who has the panel: 5 is the computer and -1 is nobody
    int mIsHome;
    cFEScreen* mScreen;
    unsigned int mTeam;
    int mIsReady;
    int mShowsPlayerInfo;
    int mResult; // of an extra panel: 1 when it was closed with the choice, 2 without
};

class cFEControllerSelect;
class cFEUserProfPopup;

// A screen with panels. In progress.
class cFEPanelScreen : public cFEMenuScreen {
public:
    cFEPanelScreen(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);
    virtual ~cFEPanelScreen() {}

    virtual void Init();
    virtual void OnEnter();
    // The bar at the bottom has these buttons.
    virtual bool OnAccept(int pad) { return false; }
    virtual bool OnBack(int pad) { return false; }
    virtual bool OnButton2(int pad) { return false; }
    virtual bool OnButton3(int pad) { return false; }
    virtual bool OnButton4(int pad) { return false; }
    // What moves the selection goes to the panel of the controller, if it has one.
    virtual bool OnUp(int pad)
    {
        if (!HasPanel(pad))
            return false;
        return GetPanel(pad)->OnUp(pad);
    }
    virtual bool OnUpReleased(int pad)
    {
        if (!HasPanel(pad))
            return false;
        return GetPanel(pad)->OnUpReleased(pad);
    }
    virtual bool OnDown(int pad)
    {
        if (!HasPanel(pad))
            return false;
        return GetPanel(pad)->OnDown(pad);
    }
    virtual bool OnDownReleased(int pad)
    {
        if (!HasPanel(pad))
            return false;
        return GetPanel(pad)->OnDownReleased(pad);
    }
    virtual bool OnLeft(int pad)
    {
        if (!HasPanel(pad))
            return false;
        return GetPanel(pad)->OnLeft(pad);
    }
    virtual bool OnLeftReleased(int pad)
    {
        if (!HasPanel(pad))
            return false;
        return GetPanel(pad)->OnLeftReleased(pad);
    }
    virtual bool OnRight(int pad)
    {
        if (!HasPanel(pad))
            return false;
        return GetPanel(pad)->OnRight(pad);
    }
    virtual bool OnRightReleased(int pad)
    {
        if (!HasPanel(pad))
            return false;
        return GetPanel(pad)->OnRightReleased(pad);
    }
    virtual bool OnPrevious(int pad)
    {
        if (!HasPanel(pad))
            return false;
        return GetPanel(pad)->OnPrevious(pad);
    }
    virtual bool OnPreviousReleased(int pad)
    {
        if (!HasPanel(pad))
            return false;
        return GetPanel(pad)->OnPreviousReleased(pad);
    }
    virtual bool OnNext(int pad)
    {
        if (!HasPanel(pad))
            return false;
        return GetPanel(pad)->OnNext(pad);
    }
    virtual bool OnNextReleased(int pad)
    {
        if (!HasPanel(pad))
            return false;
        return GetPanel(pad)->OnNextReleased(pad);
    }
    virtual bool OnPrevious2(int pad)
    {
        if (!HasPanel(pad))
            return false;
        return GetPanel(pad)->OnPrevious2(pad);
    }
    virtual bool OnPrevious2Released(int pad)
    {
        if (!HasPanel(pad))
            return false;
        return GetPanel(pad)->OnPrevious2Released(pad);
    }
    virtual bool OnNext2(int pad)
    {
        if (!HasPanel(pad))
            return false;
        return GetPanel(pad)->OnNext2(pad);
    }
    virtual bool OnNext2Released(int pad)
    {
        if (!HasPanel(pad))
            return false;
        return GetPanel(pad)->OnNext2Released(pad);
    }
    virtual bool Unk210(int pad)
    {
        if (!HasPanel(pad))
            return false;
        return GetPanel(pad)->Unk210(pad);
    }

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
