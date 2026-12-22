// fefranchiseoptions.h: SMARTOPTIONS with the stamp OPTIONS_FRANCHISE. The factory (0x800BCF98)
// builds this version of the options menu for it; the name of the class is ours (evidence.tsv).
#ifndef FEFRANCHISEOPTIONS_H
#define FEFRANCHISEOPTIONS_H

#include "common/frontend/screens/fesmartoptions.h"

// The options of a franchise that is being played.
class cFEFranchiseOptions : public cFESmartOptions {
public:
    cFEFranchiseOptions(const char* name, bool visible, bool enabled, int x, int y, int width,
                        int height, int layer);
    virtual ~cFEFranchiseOptions() {}

    virtual void OnEnter();
    virtual void Update();
    virtual bool OnAccept(int pad);
};

#endif
