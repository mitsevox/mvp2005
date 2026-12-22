// fenotifiedsimprog.h: NOTIFIEDSIMPROG, one of the menu screens. The factory (0x800BCF98) builds
// cFENotifiedSimProg for that name.
#ifndef FENOTIFIEDSIMPROG_H
#define FENOTIFIEDSIMPROG_H

#include "common/frontend/fepopup.h"

// The popup that simulates days of the franchise and shows how far it is. Only what the main menu of
// the franchise calls. In progress.
class cFENotifiedSimProg : public cFEOverlay {
public:
    cFENotifiedSimProg(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer);

    void Unk804704EC(int, int, int, int);
    void Unk80470558(int, int, int, int);
    void Unk80470710(int);
    void Unk804705F0(int value, int value2, int value3);
    void Unk8049A6C4();
    void Unk8049A760();
    void Unk8049A7E4();
};

#endif
