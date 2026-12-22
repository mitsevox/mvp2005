// fetuningoptions.h: SMARTOPTIONS with the stamp OPTIONS_TUNING. The factory (0x800BCF98) builds
// this version of the options menu for it; the name of the class is ours (evidence.tsv).
#ifndef FETUNINGOPTIONS_H
#define FETUNINGOPTIONS_H

#include "common/frontend/fecardaccess.h"
#include "common/frontend/screens/feunksmartoptions.h"

// The numbers that tune the game, a set of them for each difficulty.
class cFETuningOptions : public cFEUnkSmartOptions, public cFECardAccess {
public:
    cFETuningOptions(const char* name, bool visible, bool enabled, int x, int y, int width,
                     int height, int layer);
    virtual ~cFETuningOptions() {}

    virtual void OnEnter();
    virtual void OnExit();
    virtual bool OnAccept(int pad);
    virtual bool OnPrevious(int pad);
    virtual bool OnPreviousReleased(int pad);
    virtual bool OnNext(int pad);
    virtual bool OnNextReleased(int pad);
    virtual void OnSpin(cFESpinGroup* spin, bool next);

private:
    enum eCopy { SAVE_NUMBERS, LOAD_NUMBERS };
    // Copies the numbers of every difficulty between the game's settings and the saved ones.
    void CopyNumbers(eCopy direction);
    // Keeps the numbers that show, and shows those of the difficulty that is picked now.
    void ShowDifficulty();
};

#endif
