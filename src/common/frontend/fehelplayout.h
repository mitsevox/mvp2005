// fehelplayout.h: cFEHelpLayout, a layout that shows the help line of the screen that is up. The
// path and every name here are ours (evidence.tsv).
#ifndef FEHELPLAYOUT_H
#define FEHELPLAYOUT_H

#include "common/frontend/felayout.h"
#include "common/frontend/fetext.h"

class cFEHelpLayout : public cFELayout {
public:
    cFEHelpLayout(const char* name);

    // Does what CallUntilUsed does.
    virtual void CallFromLastScreen(int pad, ButtonFunction function);

    cFEText* GetHelpText() { return mHelpText; }

private:
    cFEText* mHelpText; // 0x1CC the line itself, or 0 when the layout has none
};

#endif
