// fefemailfrequency.h: FEMAILFREQUENCY, one of the menu screens. The factory (0x800BCF98) builds
// cFEFEmailFrequency for that name.
#ifndef FEFEMAILFREQUENCY_H
#define FEFEMAILFREQUENCY_H

#include "common/frontend/fescreen.h"

class cFEGridGroup;

// How often the franchise sends each kind of message. In progress.
class cFEFEmailFrequency : public cFEMenuScreen {
public:
    cFEFEmailFrequency(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer);
    virtual ~cFEFEmailFrequency() {}

    virtual void Init();
    virtual void OnEnter();
    virtual void OnExited();
    virtual bool OnUp(int pad);
    virtual bool OnUpReleased(int pad);
    virtual bool OnDown(int pad);
    virtual bool OnDownReleased(int pad);
    virtual bool OnLeft(int pad);
    virtual bool OnLeftReleased(int pad);
    virtual bool OnRight(int pad);
    virtual bool OnRightReleased(int pad);
    virtual void OnNavBar(int command, int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);

    // Fills the list with how often each kind of message is sent.
    void UpdateList();
    static void Unk804B0504(int choice, cFEMenuScreen* owner);

private:
    cFEGridGroup* mCell;
    int mUnk138;
    char mPad13C[0x40]; // Not read yet.
};

#endif
