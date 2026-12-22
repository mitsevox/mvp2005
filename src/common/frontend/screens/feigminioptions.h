// feigminioptions.h: IGMINIOPTIONS and INGAMEGMOPTMENU, the choice of options in the pause menu.
// The factory builds the class for both names (0x800BCF98); the first gives it its name.
#ifndef FEIGMINIOPTIONS_H
#define FEIGMINIOPTIONS_H

#include "common/frontend/fescreen.h"

class cFENavBar;

// A menu of the option screens, without those that the game that is played has no use for.
class cFEIGMiniOptions : public cFEMenuScreen {
public:
    cFEIGMiniOptions(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);

    virtual void OnEnter();
    virtual void OnNavBar(int command, int pad);
    virtual void SetEnabled(bool enabled);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);

private:
    void FillMenu();
    void ShowChoices(const int* hidden, int count);

    enum { NUM_CHOICES = 5 };

    bool IsPadAllowed(int pad);
    bool IsHidden(int choice, const int* hidden, int count);

    cFEGridGroup* mMenu;
    cFENavBar* mNavBar;
    int mChoices[NUM_CHOICES]; // the choice on each row
};

#endif
