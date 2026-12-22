// fegamemodes.h: GAMEMODES, one of the menu screens. The factory (0x800BCF98) builds cFEGameModes
// for that name.
#ifndef FEGAMEMODES_H
#define FEGAMEMODES_H

#include "common/frontend/fescreen.h"

// The kinds of game to choose from: each row of the menu is named after the screen that it opens.
// In progress.
class cFEGameModes : public cFEMenuScreen {
public:
    cFEGameModes(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                 int layer)
        : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {}

    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnAccept(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual void GetNextScreen(char* name);

    void ShowFaces();
    static void OnManagerAnswer(int choice, cFEMenuScreen* owner);
};

#endif
