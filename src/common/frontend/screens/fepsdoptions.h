// fepsdoptions.h: SMARTOPTIONS with the stamp OPTIONS_PITCHER_SHOWDOWN. The factory (0x800BCF98)
// builds this version of the options menu for it; the name of the class is ours (evidence.tsv).
#ifndef FEPSDOPTIONS_H
#define FEPSDOPTIONS_H

#include "common/frontend/screens/fesmartoptions.h"

// What a pitcher showdown is played with.
class cFEPsdOptions : public cFESmartOptions {
public:
    cFEPsdOptions(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                  int layer);
    virtual ~cFEPsdOptions() {}

    virtual void OnEnter();
};

#endif
