// femgbattingoptions.h: SMARTOPTIONS with the stamp MINIGAME_BATTING. The factory (0x800BCF98)
// builds this version of the options menu for it; the name of the class is ours (evidence.tsv).
#ifndef FEMGBATTINGOPTIONS_H
#define FEMGBATTINGOPTIONS_H

#include "common/frontend/screens/fesmartoptions.h"

// What the hitting minigame is played with.
class cFEMGBattingOptions : public cFESmartOptions {
public:
    cFEMGBattingOptions(const char* name, bool visible, bool enabled, int x, int y, int width,
                        int height, int layer);
    virtual ~cFEMGBattingOptions() {}

    virtual void OnEnter();
    virtual void OnExited();
    virtual bool OnAccept(int pad);
    virtual void Update();
};

#endif
