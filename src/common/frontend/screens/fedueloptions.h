// fedueloptions.h: SMARTOPTIONS with the stamp OPTIONS_BATTERPITCHERDUEL. The factory
// (0x800BCF98) builds this version of the options menu for it; the name of the class is ours
// (evidence.tsv).
#ifndef FEDUELOPTIONS_H
#define FEDUELOPTIONS_H

#include "common/frontend/screens/fesmartoptions.h"

// What a duel of a batter and a pitcher is played with.
class cFEDuelOptions : public cFESmartOptions {
public:
    cFEDuelOptions(const char* name, bool visible, bool enabled, int x, int y, int width,
                   int height, int layer);
    virtual ~cFEDuelOptions() {}

    virtual void OnEnter();
};

#endif
