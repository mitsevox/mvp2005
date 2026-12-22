#include "common/frontend/screens/feaudiooptions.h"

// The rows from top to bottom.
static eFEOption sAudioOptions[] = {
    OPTION_VOLUME_0, OPTION_VOLUME_3, OPTION_VOLUME_1, OPTION_VOLUME_4, OPTION_VOLUME_2
};

// Asks before changes are lost.
cFEAudioOptions::cFEAudioOptions(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFESmartOptions(name, visible, enabled, x, y, width, height, layer, true, 13156,
                      NUM_OPTIONS(sAudioOptions), sAudioOptions),
      cFECardAccess(false) {}

// Remembers the volumes there were.
void cFEAudioOptions::OnEnter() {
    cFESmartOptions::OnEnter();
    SetTitle(13190);
    for (int i = 0; i < mRowCount; ++i)
        mOldVolumes[i] = GetRow(i)->GetValue();
}

// Puts the volumes back.
void cFEAudioOptions::OnDiscard() {
    for (int i = 0; i < mRowCount; ++i) {
        GetRow(i)->SelectValue(mOldVolumes[i]);
        GetRow(i)->Store();
    }
}

// Lets the player hear the volume.
void cFEAudioOptions::OnRowChanged(int row) {
    GetRow(row)->Store();
}

// Nothing more to do than for any menu of options.
bool cFEAudioOptions::OnAccept(int pad) {
    return cFESmartOptions::OnAccept(pad);
}
