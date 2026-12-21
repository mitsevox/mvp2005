// fescreen.h: the base classes of the game's menu screens. EA's screen factory (0x800BCF98) builds a
// screen from its name ("MAINMENU", "DRAFTORDER") and hands it the values its layout gives. The
// class and method names are ours (evidence.tsv).
#ifndef FESCREEN_H
#define FESCREEN_H

#include "common/frontend/feelement.h"

#include <string.h>

class cFEScreenAnim;

// The name of a screen, as the front end keeps it: 15 characters and the end of the string.
class cFEScreenName {
public:
    cFEScreenName();                 // empty (0x8035682C)
    cFEScreenName(const char* text); // 0x803567FC
    cFEScreenName& operator=(const char* text) {
        strncpy(mText, text, sizeof(mText) - 1);
        mText[sizeof(mText) - 1] = 0;
        return *this;
    }

    char mText[16];
};

// A menu screen: the element at the top of a layout. The front end calls the On functions of the
// screen that has the controller; each returns whether the screen used the button. In progress:
// virtual functions named by their slot are not read yet.
class cFEScreen : public cFEGroup {
public:
    cFEScreen(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
              int layer);
    virtual ~cFEScreen();

    virtual void Draw();
    virtual void Init();
    virtual void Update();
    virtual void SetVisible(bool visible);
    virtual void SetEnabled(bool enabled);
    virtual bool Unk0B0(int value);
    virtual bool Unk0B8(int value);

    virtual void AddElement(cFEElement* element);
    virtual void AddAnim(cFEScreenAnim* anim);
    // The screen comes up; plays its "ENTER" animation.
    virtual void OnEnter();
    // The screen goes away.
    virtual void OnExit();
    // The last thing a screen does before it is gone, once, if MarkEntered was called.
    virtual void OnExited() {}
    virtual void MarkEntered() { mEntered = true; }

    virtual bool OnAccept() { return false; }
    virtual bool OnBack() { return false; }
    virtual bool Unk158() { return false; }
    virtual bool Unk160() { return false; }
    virtual bool Unk168() { return false; }

    // The directions, pressed and let go.
    virtual bool OnUp();
    virtual bool OnUpReleased() { return false; }
    virtual bool OnDown();
    virtual bool OnDownReleased() { return false; }
    virtual bool OnLeft() { return false; }
    virtual bool OnLeftReleased() { return false; }
    virtual bool OnRight() { return false; }
    virtual bool OnRightReleased() { return false; }

    // The first pair of buttons that page through a choice, pressed and let go.
    virtual bool OnPrevious() { return false; }
    virtual bool OnPreviousReleased() { return false; }
    virtual bool OnNext() { return false; }
    virtual bool OnNextReleased() { return false; }
    // The second pair.
    virtual bool OnPrevious2() { return false; }
    virtual bool OnPrevious2Released() { return false; }
    virtual bool OnNext2() { return false; }
    virtual bool OnNext2Released() { return false; }

    virtual bool Unk1F0() { return false; }
    virtual bool Unk1F8() { return false; }
    virtual bool Unk200() { return false; }
    virtual bool Unk208() { return false; }
    virtual bool Unk210() { return OnAccept(); }

    virtual void Unk218(int value, int value2) {}
    // A spin group of the screen moved on (next) or back.
    virtual void OnSpin(cFESpinGroup* spin, bool next) {}
    virtual void Unk228() {}
    virtual void Unk230() {}
    virtual void Unk238() {}
    virtual void Unk240() {}
    virtual int Unk248() { return 0; }
    virtual int Unk250() { return 0; }
    virtual int Unk258() { return 0; }
    virtual void Unk260();
    virtual int Unk268() { return 0; }
    virtual void Unk270();

private:
    cFEElement* mLastElement;
    unsigned int mEntered : 1;
    unsigned int mUnk48Bit1 : 1;
    unsigned int mLinked : 1;
    unsigned int mUnk48Bits : 29;
    cFEScreenAnim* mFirstAnim;
    char mPad50[4];  // Not read by the code matched so far.
    char mUnk54[16]; // A second name, used instead of mName when it is set.
    cFEScreen* mUnk64;
    cFEScreen* mUnk68[50]; // The screens named after this one with a number added.
};

// A screen that hands over to the next one. All the franchise and owner mode screens derive from it.
class cFEMenuScreen : public cFEScreen {
public:
    cFEMenuScreen(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer)
        : cFEScreen(name, visible, enabled, x, y, width, height, layer) {
        mUnk130 = 0;
    }

    // Writes the name of the screen to go on to; empty when there is none.
    virtual void GetNextScreen(char* name) { name[0] = 0; }
    virtual void SetUnk130(int value) { mUnk130 = value; }
    virtual int GetUnk130() { return mUnk130; }
    virtual void Unk290() {}
    virtual void Unk298() {}

private:
    int mUnk130;
};

#endif
