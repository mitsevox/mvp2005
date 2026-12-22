// fenewfranchiseoptions.h: SMARTOPTIONS with the stamp OPTIONS_NEW_FRANCHISE. The factory
// (0x800BCF98) builds this version of the options menu for it; the name of the class is ours
// (evidence.tsv).
#ifndef FENEWFRANCHISEOPTIONS_H
#define FENEWFRANCHISEOPTIONS_H

#include "common/frontend/screens/fesmartoptions.h"

// What a new franchise starts with.
class cFENewFranchiseOptions : public cFESmartOptions {
public:
    cFENewFranchiseOptions(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer);
    virtual ~cFENewFranchiseOptions() {}

    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual void OnExited();
    virtual void DoWork();

private:
    // Keeps the choices and goes on.
    void Start();

    static void OnWaitOver(cFEMenuScreen* screen);
    static void OnWaitDone(cFEMenuScreen* screen);
};

#endif
