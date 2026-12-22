// fehrdoptions.h: SMARTOPTIONS with the stamp OPTIONS_HRD. The factory (0x800BCF98) builds this
// version of the options menu for it; the name of the class is ours (evidence.tsv).
#ifndef FEHRDOPTIONS_H
#define FEHRDOPTIONS_H

#include "common/frontend/screens/fesmartoptions.h"

// What a home run showdown is played with.
class cFEHrdOptions : public cFESmartOptions {
public:
    cFEHrdOptions(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);
    virtual ~cFEHrdOptions() {}

    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual void OnExited();
};

#endif
