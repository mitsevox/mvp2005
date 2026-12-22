// fefcontsignmenu.h: FCONTSIGNMENU, one of the menu screens. The factory (0x800BCF98) builds
// cFEFContSignMenu for that name.
#ifndef FEFCONTSIGNMENU_H
#define FEFCONTSIGNMENU_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// The franchise menu that leads to the contracts of the players: sign them one by one, or let the
// game do it. In progress.
class cFEFContSignMenu : public cFEMenuScreen {
public:
    cFEFContSignMenu(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);

    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

    static void AskToFinish(cFEMenuScreen* screen);

    static void OnFinished(cFEMenuScreen* screen);
    void AskContinue();
    static void Unk8044F284(int choice, cFEMenuScreen* owner);
    void AskRelease();
    static void OnReleaseAnswer(int choice, cFEMenuScreen* owner);

private:
    char mPad134[0x4]; // Not read yet.
    cFEGridGroup* mCell;
};

#endif
