// fetwoteamscreen.h: what the screens on which the two sides get ready for a game are built on. It
// has no name in the game's data; ours is recorded in evidence.tsv.
#ifndef FETWOTEAMSCREEN_H
#define FETWOTEAMSCREEN_H

#include "common/frontend/fepanelscreen.h"
#include "common/frontend/screens/fepanelstack.h"

// The user of each side goes through the panels of that side. A user without an opponent does the
// other side as well where the screen allows that. The game starts once both sides are ready.
class cFETwoTeamScreen : public cFEPanelScreen {
public:
    cFETwoTeamScreen(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);
    virtual ~cFETwoTeamScreen() {}

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnLeft(int pad);
    virtual bool OnRight(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);
    virtual void OnGridMove(cFEGridGroup* grid);
    virtual void OnBeginFrame();
    virtual void OnEndFrame();
    virtual bool OnClick(cFEElement* element);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual bool OnRightClick(cFEElement* element, int row, int column, int value);

    virtual cFEPanel* GetPanel(int pad);
    virtual void OnCancel() {}
    virtual void OnConfirm() {}
    virtual void OnExtraClosed(int id, int isHome, bool confirmed);
    virtual int HasPanel(int pad);
    virtual void UpdateControllers();
    virtual int AreControllersStored() { return mControllersStored; }
    // Closes a side on the bar with the controllers.
    virtual void LockController(int side);
    // Takes the profile away from the user of a side.
    virtual void ClearProfile(int side);
    // Shows the profile of the user of a side, and may start with the team the profile likes.
    virtual void ShowProfile(int side, int usesTeam);

protected:
    // Hands the controller of the user who sets up both sides to the other side.
    void SwitchSides();
    void GoBack();
    // Whether the user is on the side that had no controller.
    bool HasSwitched();
    cFEPanelStack* GetPanels(int pad);
    void ClearReady(int side);
    void SetReady(int side);
    bool IsReady(int side);
    // The bar with the details of the selected player.
    void HidePlayerInfo(int side);
    void ShowPlayerInfo(int side);
    bool IsPlayerInfoShown(int side);
    // The records do not count when the sides changed during the game, so the user is asked first.
    void AskToStart();
    static void OnStartAnswer(int choice, cFEMenuScreen* owner);
    bool HaveSidesChanged();

    cFEPanelStack mAwayPanels;
    cFEPanelStack mHomePanels;
    cFEGroup* mAwayReady; // says that the side is ready
    cFEGroup* mHomeReady;
    int mCanSwitchSides;
    int mOldHome; // the controllers that had the sides when the screen came up, or -1
    int mOldAway;
};

#endif
