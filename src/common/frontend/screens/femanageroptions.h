// femanageroptions.h: SMARTOPTIONS with the stamp OPTIONS_MANAGERCHALLENGE. The factory
// (0x800BCF98) builds this version of the options menu for it; the name of the class is ours
// (evidence.tsv).
#ifndef FEMANAGEROPTIONS_H
#define FEMANAGEROPTIONS_H

#include "common/frontend/screens/fesmartoptions.h"

// What a manager mode game is played with.
class cFEManagerOptions : public cFESmartOptions {
public:
    cFEManagerOptions(const char* name, bool visible, bool enabled, int x, int y, int width,
                      int height, int layer);
    virtual ~cFEManagerOptions() {}

    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual void OnExited();
    virtual void DoWork();

private:
    void Start();
    static void OnWaitOver(cFEMenuScreen* screen);
    static void OnWaitDone(cFEMenuScreen* screen);
};

#endif
