// feingameendofgame.h: INGAMEENDOFGAME, the menu that comes up when a game is over. The factory
// builds it for that name (0x800BCF98), which gives the class its name.
#ifndef FEINGAMEENDOFGAME_H
#define FEINGAMEENDOFGAME_H

#include "common/frontend/fescreen.h"

class cFENavBar;
class cFEPopup;

// Shows the score and the pitchers who won, lost and saved the game. The player can look at the
// box score, play again or leave; the last two ask first.
class cFEIngameEndOfGame : public cFEMenuScreen {
public:
    cFEIngameEndOfGame(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer);

    virtual bool OnButton4(int pad);
    virtual bool OnBack(int pad);
    virtual bool OnAccept(int pad);
    virtual void GetNextScreen(char* name);
    virtual void Init();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual void SetEnabled(bool enabled);

private:
    void Ask(int textId, int pad);
    void CloseBox();
    static bool MayLeaveBox();
    static void OnAnswer(int choice, cFEMenuScreen* owner);
    bool Leave();
    int GetChoice();
    int FindChoice(const char* name);
    void OnQuitPicked();
    void OnDeclined();

    // What the lines of the menu do.
    enum { CHOICE_BOXSCORE, CHOICE_REMATCH, CHOICE_QUIT };

    cFEPopup* mPopup; // the box that asks, while it is up
    cFENavBar* mNavBar;
    cFEGridGroup* mMenu;
    int mUnk140; // not read by the code matched so far
};

#endif
