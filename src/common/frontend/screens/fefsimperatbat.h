// fefsimperatbat.h: FSIMPERATBAT, one of the menu screens. The factory (0x800BCF98) builds
// cFEFsimperatbat for that name.
#ifndef FEFSIMPERATBAT_H
#define FEFSIMPERATBAT_H

#include "common/frontend/fescreen.h"

// Simulates a game of the franchise one at bat after the other: the field, the batter against the
// pitcher, and the orders the user gives. In progress.
class cFEFsimperatbat : public cFEMenuScreen {
public:
    cFEFsimperatbat(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnPrevious(int pad);
    virtual bool OnPreviousReleased(int pad);
    virtual bool OnNext(int pad);
    virtual bool OnNextReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void Unk238();
    virtual bool OnPointer(cFEElement* element, int row, int column, int value);

    float Unk804920B8(int value);
    void CheerPlay();
    void Unk804983A8();
    void Unk80498580();
    static void OnPopupClosed(int choice, cFEMenuScreen* owner);
    static void OnMessageClosed(int choice, cFEMenuScreen* owner);

private:
    char mPad134[0xc]; // Not read yet.
    int mUnk140;
    char mPad144[0x3c]; // Not read yet.
    int mUnk180;
    int mUnk184;
    char mPad188[0x440]; // Not read yet.
};

#endif
