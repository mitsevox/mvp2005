// femgpitchingoptions.h: SMARTOPTIONS with the stamps MINIGAME_PITCHING and
// MINIGAME_PITCHING_UNTIMED. The factory (0x800BCF98) builds this version of the options menu
// for them; the name of the class is ours (evidence.tsv).
#ifndef FEMGPITCHINGOPTIONS_H
#define FEMGPITCHINGOPTIONS_H

#include "common/frontend/screens/fesmartoptions.h"

// What the pitching minigame is played with.
class cFEMGPitchingOptions : public cFESmartOptions {
public:
    cFEMGPitchingOptions(const char* name, bool visible, bool enabled, int x, int y, int width,
                         int height, int layer);
    virtual ~cFEMGPitchingOptions() {}

    virtual void OnEnter();
    virtual void OnExited();
    virtual bool OnAccept(int pad);
    virtual void Update();
};

#endif
