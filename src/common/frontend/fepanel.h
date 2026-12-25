// fepanel.h: the panels that a menu screen shows one after the other for each of two users.
#ifndef FEPANEL_H
#define FEPANEL_H

#include "common/frontend/fescreen.h"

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
    // What stands for a controller when no user has the panel.
    enum { PAD_NOBODY = -1, PAD_COMPUTER = 5 };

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
    int GetController() const { return mController; }
    // Whether a user has the panel.
    bool HasUser() const {
        if (mController != PAD_COMPUTER && mController != PAD_NOBODY)
            return true;
        return false;
    }
    unsigned int GetTeam() const { return mTeam; }
    void SetTeam(unsigned int team) { mTeam = team; }

protected:
    int mIsAllowed; // 0 while what shows is locked
    int mController; // who has the panel
    int mIsHome;
    cFEScreen* mScreen;
    unsigned int mTeam;
    int mIsReady;
    int mShowsPlayerInfo;
    int mResult; // of an extra panel: 1 when it was closed with the choice, 2 without
};

#endif
