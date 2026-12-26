// feftermination.h: FTERMINATION, one of the menu screens. The factory (0x800BCF98) builds
// cFEFTermination for that name.
#ifndef FEFTERMINATION_H
#define FEFTERMINATION_H

#include "common/frontend/fescreen.h"

class cFEPopup;

// Tells the manager of a franchise that the job is lost, and whether another team offers a new one.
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
    virtual void OnBeginFrame();
    virtual void OnEndFrame();
    virtual bool OnClick(cFEElement* element);
    virtual void GetNextScreen(char* name);

    static void OnPopupClosed(int choice, cFEMenuScreen* screen);
    // The message has to be closed with its button.
    static bool MayNotLeave();

private:
    cFEPopup* mPopup;
    int mHasOffer;
};

#endif
