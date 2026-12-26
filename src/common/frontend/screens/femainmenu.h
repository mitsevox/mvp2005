// femainmenu.h: MAINMENU, one of the menu screens. The factory (0x800BCF98) builds cFEMainMenu for
// that name.
#ifndef FEMAINMENU_H
#define FEMAINMENU_H

#include "common/frontend/fedemo.h"
#include "common/frontend/fescreen.h"

class cFEPopup;
class cFEScreenAnim;

// The main menu of the game.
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
    virtual void OnEndFrame();
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column);
    virtual void GetNextScreen(char* name);
    virtual void OfferProfile();

    // The test of loading while the menus are up.
    void TestLoading();
    // One of the stadiums, by its place in the list.
    static unsigned int PickRandomStadium();
    static void OnQuitAnswer(int choice, cFEMenuScreen* owner);
    void AskForProfile();
    static void OnProfileAnswer(int choice, cFEMenuScreen* owner);
    // The question whether to quit has to be answered.
    static bool MayNotLeave() { return false; }

private:
    cFEPopup* mPopup;
    cFEDemo mDemo;
    // The special animation the screen came in with, if it did.
    cFEScreenAnim* mIntro;
    // Where the pointer was. The GameCube has none.
    int mPointerX;
    int mPointerY;
    int mHasAsked; // whether to make a profile
};

// A random number from 0 up to, but not including, the given one.
unsigned int RangedRandInt(unsigned int upperBound);
// The key of any player of any team.
unsigned int PickRandomPlayer();

#endif
