// fenewowneroptions.h: SMARTOPTIONS with the stamp OPTIONS_NEW_OWNERMODE. The factory (0x800BCF98)
// builds this version of the options menu for it; the name of the class is ours (evidence.tsv).
#ifndef FENEWOWNEROPTIONS_H
#define FENEWOWNEROPTIONS_H

#include "common/frontend/screens/fesmartoptions.h"

// What a new owner mode starts with.
class cFENewOwnerOptions : public cFESmartOptions {
public:
    cFENewOwnerOptions(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer);
    virtual ~cFENewOwnerOptions() {}

    virtual void Init();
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
