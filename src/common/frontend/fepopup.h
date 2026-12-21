// fepopup.h: the box that asks the player something over a menu screen. The factory builds it for
// "POPUP" (0x800BCF98), which gives the class its name; the rest is ours (evidence.tsv).
#ifndef FEPOPUP_H
#define FEPOPUP_H

#include "common/frontend/fescreen.h"

// What a popup calls when the player has picked one of its lines.
typedef void (*cFEPopupCallback)(int choice, cFEMenuScreen* owner);

// The screens that lie over another one (POPUP, AUTOCOMPLETE, TRADECONFIRM). In progress: virtual
// functions named by their slot are not read yet.
class cFEOverlay : public cFEMenuScreen {
public:
    cFEOverlay(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
               int layer);

    virtual void Unk2A0(int value) { mUnk140 = value; }
    virtual void Unk2A8(int value) { mUnk144 = value; }
    virtual void Open();
    virtual void Close();
    virtual void SetOwner(cFEMenuScreen* owner) { mOwner = owner; }
    virtual void Unk2C8(bool value);
    virtual int Unk2D0() { return mUnk140; }
    virtual int Unk2D8() { return mUnk144; }

private:
    int mUnk134;
    int mUnk138;
    int mUnk13C;
    int mUnk140;
    int mUnk144;
    cFEMenuScreen* mOwner;
};

// The box itself: a question and up to four lines to pick from. In progress.
class cFEPopup : public cFEOverlay {
public:
    cFEPopup(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
             int layer);

    virtual int Unk2E0();

    // Sets the box up; Open shows it. The texts are ids in the language file, 0 for none.
    void Set(cFEMenuScreen* owner, cFEPopupCallback callback, cFEPopupCallback callback2E0,
             int textId, int choiceCount, int unk, int selected, int choice1, int choice2,
             int choice3, int choice4, int unkSize, int unk30C); // 0x80131F34

private:
    char mPad14C[0xCCC]; // The callbacks, the texts and the state of the box, not read yet.
};

#endif
