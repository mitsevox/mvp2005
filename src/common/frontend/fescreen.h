// fescreen.h: the base classes of the game's menu screens. EA's screen factory (0x800BCF98) builds a
// screen from its name ("MAINMENU", "DRAFTORDER") and hands it the values its layout gives. The
// class and method names are ours (evidence.tsv).
#ifndef FESCREEN_H
#define FESCREEN_H

#include "common/frontend/feelement.h"

#include <string.h>

class cFEScreenAnim;

// The name of a screen, as the front end keeps it: 15 characters and the end of the string.
class cFENameText {
public:
    cFENameText() { Clear(); }
    cFENameText(const char* text) { *this = text; }

    cFENameText& operator=(const char* text) {
        strcpy(mText, text);
        return *this;
    }
    void Clear() { mText[0] = 0; }

    char mText[16];
};

class cFEScreenName : public cFENameText {
public:
    cFEScreenName() {}
    cFEScreenName(const char* text) : cFENameText(text) {}
    cFEScreenName& operator=(const char* text) {
        strncpy(mText, text, sizeof(mText) - 1);
        mText[sizeof(mText) - 1] = 0;
        return *this;
    }
    operator char*() { return mText; }
};

// A menu screen: the element at the top of a layout. The front end calls the On functions of the
// screen that has the controller; most return whether the screen used the button. In progress:
// virtual functions named by their slot are not read yet.
class cFEScreen : public cFEGroup {
public:
    // One of a screen's button functions. pad is the controller, and the answer is whether the
    // screen used the button.
    typedef bool (cFEScreen::*ButtonFunction)(int pad);
    bool CallButton(int pad, ButtonFunction function) { return (this->*function)(pad); }

    cFEScreen(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
              int layer);
    virtual ~cFEScreen();

    virtual void Draw();
    virtual void Init();
    virtual void Update();
    virtual void SetVisible(bool visible);
    virtual void SetEnabled(bool enabled);
    virtual bool CheckPointer(cFEScreen* screen);
    virtual bool TakesValue(int value);

    virtual void AddElement(cFEElement* element);
    virtual void AddAnim(cFEScreenAnim* anim);
    // The screen comes up; plays its "ENTER" animation.
    virtual void OnEnter();
    // The screen goes away.
    virtual void OnExit();
    // The last thing a screen does before it is gone, once, if MarkEntered was called.
    virtual void OnExited() {}
    virtual void MarkEntered() { mEntered = true; }

    // The buttons. pad is the controller that pressed it.
    virtual bool OnAccept(int pad) { return false; }
    virtual bool OnBack(int pad) { return false; }
    virtual bool OnButton2(int pad) { return false; }
    virtual bool OnButton3(int pad) { return false; }
    virtual bool OnButton4(int pad) { return false; }

    // The directions, pressed and let go.
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad) { return false; }
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad) { return false; }
    virtual bool OnLeft(int pad) { return false; }
    virtual bool OnLeftReleased(int pad) { return false; }
    virtual bool OnRight(int pad) { return false; }
    virtual bool OnRightReleased(int pad) { return false; }

    // The first pair of buttons that page through a choice, pressed and let go.
    virtual bool OnPrevious(int pad) { return false; }
    virtual bool OnPreviousReleased(int pad) { return false; }
    virtual bool OnNext(int pad) { return false; }
    virtual bool OnNextReleased(int pad) { return false; }
    // The second pair.
    virtual bool OnPrevious2(int pad) { return false; }
    virtual bool OnPrevious2Released(int pad) { return false; }
    virtual bool OnNext2(int pad) { return false; }
    virtual bool OnNext2Released(int pad) { return false; }

    virtual bool OnR3(int pad) { return false; } // the C stick up on this console
    virtual bool OnR3Released(int pad) { return false; } // the C stick let go from there
    virtual bool OnL3Released(int pad) { return false; } // no button on this console
    virtual bool OnZ(int pad) { return false; }
    // The menu goes through its screens by itself: does what the button to accept does.
    virtual bool OnAutoAdvance(int pad) { return OnAccept(pad); }

    // A button of the navigation bar was pressed; command is what the screen gave the button.
    virtual void OnNavBar(int command, int pad) {}
    // A spin group of the screen moved on (next) or back.
    virtual void OnSpin(cFESpinGroup* spin, bool next) {}
    // The selection of a table of the screen moved.
    virtual void OnGridMove(cFEGridGroup* grid) {}
    // The bar at the top turned to another level or team.
    virtual void OnTopBarChange(int level, int team) {}
    // Before and after the work of a frame, in which the buttons are handled.
    virtual void OnBeginFrame() {}
    virtual void OnEndFrame() {}
    // The pointer clicked an element of the screen.
    virtual bool OnClick(cFEElement* element) { return false; }
    // The pointer picked an element of the screen; row and column are the cell of a grid.
    virtual bool OnPointer(cFEElement* element, int cell, int row, int column) { return false; }
    // The same with the pointer's other button.
    virtual bool OnRightClick(cFEElement* element, int cell, int row, int column) { return false; }
    // Counts to the depth of every element. What it printed is gone.
    virtual void PrintElements();
    // Whether the screen has no arrangements to look for.
    virtual int HasNoArrangements() { return 0; }
    virtual void OnBeforeEnterAnim();

    // The animation with this name; 0 when the screen has none.
    cFEScreenAnim* FindAnim(const char* name);
    bool IsAnimating();
    // Has the screen use the arrangements of another one.
    void SetArrangementName(const char* name);
    // A random number from 0 up to but not including limit; 0 when there is no limit.
    unsigned int GetRandom(unsigned int limit);
    // Whether the screen only says where the elements of another one are.
    void SetIsArrangement(bool isArrangement) { mIsArrangement = isArrangement; }
    bool IsArrangement() const { return mIsArrangement; }
    // Finds the arrangements of the screen, once.
    void FindArrangements();

protected:
    // Moves the screen on to where its animations are now.
    void UpdateAnims();

private:
    // A moment of an animation: two arrangements, and how far it is from one to the other.
    struct Blend {
        int mFrom;
        int mTo;
        float mAmount;
    };

    // Places an element, those after it and those in them as the animations say.
    void BlendElements(cFEElement* element, const Blend* blends, int count);

    cFEElement* mLastElement;
    unsigned int mEntered : 1;
    unsigned int mIsArrangement : 1; // only says where the elements of another screen are
    unsigned int mArrangementsFound : 1;
    unsigned int mUnk48Bits : 29;
    cFEScreenAnim* mFirstAnim;
    char mPad50[4];             // Not read by the code matched so far.
    char mArrangementName[16];  // used instead of mName when it is set
    cFEScreen* mShown;          // the screen that is seen: this one, unless it is an arrangement
    cFEScreen* mArrangements[50]; // the screens named after this one with a number added
};

// A screen that hands over to the next one. All the franchise and owner mode screens derive from it.
class cFEMenuScreen : public cFEScreen {
public:
    cFEMenuScreen(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer)
        : cFEScreen(name, visible, enabled, x, y, width, height, layer) {
        mQuiet = 0;
    }

    // Writes the name of the screen to go on to; empty when there is none.
    virtual void GetNextScreen(char* name) { name[0] = 0; }
    // Whether the way out of the screen makes no sound.
    virtual void SetQuiet(int value) { mQuiet = value; }
    virtual int GetQuiet() { return mQuiet; }
    // Puts the button for the user profiles on the navigation bar.
    virtual void OfferProfile() {}
    virtual void UnusedMenuHook() {}

private:
    int mQuiet;
};

#endif
