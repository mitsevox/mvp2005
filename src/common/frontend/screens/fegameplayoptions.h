// fegameplayoptions.h: SMARTOPTIONS with the stamp OPTIONS_GAMEPPLAY. The factory (0x800BCF98)
// builds this version of the options menu for it; the name of the class is ours (evidence.tsv).
#ifndef FEGAMEPLAYOPTIONS_H
#define FEGAMEPLAYOPTIONS_H

#include "common/frontend/fecardaccess.h"
#include "common/frontend/screens/feunksmartoptions.h"

// How a single game is played.
class cFEGameplayOptions : public cFEUnkSmartOptions, public cFECardAccess {
public:
    cFEGameplayOptions(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer);
    virtual ~cFEGameplayOptions() {}

    virtual void OnEnter();
    virtual bool OnAccept(int pad);
    virtual void Update();
};

#endif
