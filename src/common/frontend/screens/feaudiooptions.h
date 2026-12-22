// feaudiooptions.h: SMARTOPTIONS with the stamp OPTIONS_AUDIO. The factory (0x800BCF98) builds this
// version of the options menu for it; the name of the class is ours (evidence.tsv).
#ifndef FEAUDIOOPTIONS_H
#define FEAUDIOOPTIONS_H

#include "common/frontend/fecardaccess.h"
#include "common/frontend/screens/fesmartoptions.h"

// The volumes. A change is heard at once and taken back if it is not kept.
class cFEAudioOptions : public cFESmartOptions, public cFECardAccess {
public:
    cFEAudioOptions(const char* name, bool visible, bool enabled, int x, int y, int width,
                    int height, int layer);
    virtual ~cFEAudioOptions() {}

    virtual void OnEnter();
    virtual void OnDiscard();
    virtual void OnRowChanged(int row);
    virtual bool OnAccept(int pad);

private:
    int mOldVolumes[5];
};

#endif
