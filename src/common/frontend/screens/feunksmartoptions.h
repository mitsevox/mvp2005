// feunksmartoptions.h: the options menus with a long list of the game's own rules (gameplay and
// tuning) share a second base class. The name of the class is ours (evidence.tsv).
#ifndef FEUNKSMARTOPTIONS_H
#define FEUNKSMARTOPTIONS_H

#include "common/frontend/screens/fesmartoptions.h"

// Adds two members that nothing uses in the code matched so far.
class cFEUnkSmartOptions : public cFESmartOptions {
public:
    cFEUnkSmartOptions(const char* name, bool visible, bool enabled, int x, int y, int width,
                       int height, int layer, bool askBeforeLeaving, int popupText, int rowCount,
                       const eFEOption* options)
        : cFESmartOptions(name, visible, enabled, x, y, width, height, layer, askBeforeLeaving,
                          popupText, rowCount, options),
          mUnk174(0), mUnk178(0) {}
    virtual ~cFEUnkSmartOptions() {}

    virtual void OnEnter();

private:
    int mUnk174;
    int mUnk178;
};

#endif
