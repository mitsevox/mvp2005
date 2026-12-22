// feftermination.h: FTERMINATION, one of the menu screens. The factory (0x800BCF98) builds
// cFEFTermination for that name.
#ifndef FEFTERMINATION_H
#define FEFTERMINATION_H

#include "common/frontend/fescreen.h"

// Tells the manager of a franchise that the job is lost, and whether another team offers a new one.
// In progress.
class cFEFTermination : public cFEMenuScreen {
public:
    cFEFTermination(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);

    virtual void Init();
    virtual void Update();
    virtual void OnEnter();
    virtual void OnExit();
    virtual void OnExited();
    virtual bool OnAccept(int pad);
    virtual void Unk238();
    virtual void Unk240();
    virtual bool Unk248(cFEElement* element);
    virtual void GetNextScreen(char* name);

    static void OnPopupClosed(int choice, cFEMenuScreen* screen);
    static bool Unk804A334C(int choice, int screen);

private:
    char mPad134[0x4]; // Not read yet.
    bool mHasOffer;
};

#endif
