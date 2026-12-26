// feoneteamscreen.h: what the screens on which one user gets a team ready are built on. It has no
// name in the game's data; ours is recorded in evidence.tsv.
#ifndef FEONETEAMSCREEN_H
#define FEONETEAMSCREEN_H

#include "common/frontend/fepanelscreen.h"
#include "common/frontend/screens/fepanelstack.h"

// The same as cFETwoTeamScreen for a game without an opponent, such as a mini game. The user has
// the side of the visitors.
class cFEOneTeamScreen : public cFEPanelScreen {
public:
    cFEOneTeamScreen(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);
    virtual ~cFEOneTeamScreen() {}

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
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
    // Takes the profile away from the user.
    virtual void ClearProfile();
    // Shows the user's profile, and may start with the team the profile likes.
    virtual void ShowProfile(int usesTeam);

protected:
    cFEPanelStack mPanels;
    cFEPanelStack mOtherPanels; // stays empty: nobody has the home side
};

#endif
