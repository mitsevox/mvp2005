// femainmenu.h: MAINMENU, one of the menu screens. The factory (0x800BCF98) builds cFEMainMenu for
// that name.
#ifndef FEMAINMENU_H
#define FEMAINMENU_H

#include "common/frontend/fescreen.h"

class cFEPopup;

// The main menu of the game. In progress.
class cFEMainMenu : public cFEMenuScreen {
public:
    cFEMainMenu(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                int layer);

    virtual void Init();
    virtual void Update();
    virtual void SetEnabled(bool enabled);
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnAccept(int pad);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnPrevious(int pad);
    virtual bool Unk1F0(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void Unk240();
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual void GetNextScreen(char* name);
    virtual void Unk290();

    void Unk804DEA24();
    static void OnQuitAnswer(int choice, cFEMenuScreen* owner);
    void AskForProfile();
    static void OnProfileAnswer(int choice, cFEMenuScreen* owner);
    // The question whether to quit has to be answered.
    static bool MayNotLeave() { return false; }

private:
    cFEPopup* mPopup;
    cFEDemo mDemo;
    char mPad14C[0x10]; // Not read yet.
};

#endif
