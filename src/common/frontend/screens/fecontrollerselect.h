// fecontrollerselect.h: What the screens on which the controllers choose a side have to do. It
// has no name in the game's data; ours is recorded in evidence.tsv.
#ifndef FECONTROLLERSELECT_H
#define FECONTROLLERSELECT_H

#include "common/frontend/fescreen.h"

class cBackend;

// A game has two sides, each of which can be open to the controllers or not. The screen that is
// built on this says where they go.
class cFEControllerSelect : public cFEMenuScreen {
public:
    cFEControllerSelect(const char* name, bool visible, bool enabled, int x, int y, int width,
                        int height, int layer);
    virtual ~cFEControllerSelect() {}

    virtual void SetSideOpen(int side, bool isOpen);
    // The same, and shows or hides what the screen has for the side.
    virtual void ShowSide(int side, bool isOpen) = 0;
    // Whether the controller of a side may not leave it.
    virtual void LockSide(int side, int isLocked) {}
    // The side of a controller, or -1.
    virtual int GetSide(int pad) = 0;
    // The controller of a side, or -1.
    virtual int FindController(int side) = 0;
    // Puts the controllers where a game has them; without a game, the one that opened the menu.
    virtual void SetUp(cBackend* game) {}
    virtual int IsSideOpen(int side);

private:
    bool mIsAwayOpen;
    bool mIsHomeOpen;
};

#endif
