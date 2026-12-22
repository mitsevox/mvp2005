// feautocomplete.h: AUTOCOMPLETE, one of the menu screens. The factory (0x800BCF98) builds
// cFEAutoComplete for that name.
#ifndef FEAUTOCOMPLETE_H
#define FEAUTOCOMPLETE_H

#include "common/frontend/fepopup.h"

// The popup that offers to let the game do a job of the franchise by itself, such as signing the
// players. Only what the other screens call. In progress.
class cFEAutoComplete : public cFEOverlay {
public:
    cFEAutoComplete(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                    int layer);

    // Asks about one job of the off-season for a screen, and calls back when it is done.
    void Open(int job, cFEMenuScreen* screen, void (*finished)(cFEMenuScreen* screen)); // 0x80449168
};

#endif
