// overlaymanagerbmg.h: the overlays of the batting minigame. The names are ours (evidence.tsv).
#ifndef OVERLAYMANAGERBMG_H
#define OVERLAYMANAGERBMG_H

#include "common/frontend/ingame/overlaymanager.h"

class cFEEventHandlerBMG2;

class cOverlayManagerBMG : public cOverlayManager {
public:
    cOverlayManagerBMG(cTPScene** scenes, int count);
    virtual ~cOverlayManagerBMG() {}
    virtual int IsBMG() { return 1; }
    virtual void ShowOverlay(int overlay);

    // The handler that keeps the points, or 0.
    cFEEventHandlerBMG2* GetHandler();
    // Which third of the plate the next pitch goes to: 0, 1 for the middle, or 2, counted from the
    // batter's side.
    int GetPitchThird();
};

#endif
