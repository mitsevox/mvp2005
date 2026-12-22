// feminigames.h: MINIGAMES, the choice of a minigame. The factory builds it for that name
// (0x800BCF98), which gives the class its name.
#ifndef FEMINIGAMES_H
#define FEMINIGAMES_H

#include "common/frontend/fescreen.h"

// The screen has two layouts, one for the main menu and one for a franchise, where each game can
// be played five times a season.
class cFEMinigames : public cFEMenuScreen {
public:
    cFEMinigames(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer);
    virtual ~cFEMinigames();

    virtual void OnEnter();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual void OnNavBar(int command, int pad);
    virtual void GetNextScreen(char* name);

private:
    cFEGridGroup* mMenu;
    int mAllPlayed; // a franchise has used up all its games
};

#endif
