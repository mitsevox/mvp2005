// feowneroptions.h: SMARTOPTIONS with the stamp OPTIONS_OWNERMODE. The factory (0x800BCF98) builds
// this version of the options menu for it; the name of the class is ours (evidence.tsv).
#ifndef FEOWNEROPTIONS_H
#define FEOWNEROPTIONS_H

#include "common/frontend/screens/fesmartoptions.h"

// The options of an owner mode that is being played.
class cFEOwnerOptions : public cFESmartOptions {
public:
    cFEOwnerOptions(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);
    virtual ~cFEOwnerOptions() {}

    virtual void OnEnter();
    virtual void Update();
    virtual bool OnAccept(int pad);
};

#endif
