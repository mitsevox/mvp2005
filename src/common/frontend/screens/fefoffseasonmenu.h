// fefoffseasonmenu.h: FOFFSEASONMENU, one of the menu screens. The factory (0x800BCF98) builds
// cFEFOffSeasonMenu for that name.
#ifndef FEFOFFSEASONMENU_H
#define FEFOFFSEASONMENU_H

#include "common/frontend/fescreen.h"

class cFEAutoComplete;
class cFEGridGroup;
class cFEPopup;

// The franchise's menu between two seasons.
class cFEFOffSeasonMenu : public cFEMenuScreen {
public:
    cFEFOffSeasonMenu(const char* name, bool visible, bool enabled, int x, int y, int width,
                      int height, int layer);

    virtual void Update();
    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual void GetNextScreen(char* name);

    // The questions of the menu have to be answered with their buttons.
    static bool MayNotLeave() { return false; }

    // Ticks off the steps that are done and selects the next.
    void ShowSteps();
    // Whether the selected row is further on than the next step.
    bool SkipsSteps();
    // Shows what the roster still needs while its row cannot be picked.
    void ShowRequirements();
    // Simulates the off-season up to the selected step.
    void Simulate();
    // Opens the next screen.
    void GoOn();
    static void OnFinished(cFEMenuScreen* screen);
    static void OnSimulateAnswer(int choice, cFEMenuScreen* owner);
    static void OnQuitAnswer(int choice, cFEMenuScreen* owner);

private:
    cFEGridGroup* mCell;
    cFEPopup* mPopup;
    cFEAutoComplete* mAutoComplete;
};

#endif
