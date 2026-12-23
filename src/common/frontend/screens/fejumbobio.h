// fejumbobio.h: JUMBOBIO, a player on the ballpark's big screen.
#ifndef FEJUMBOBIO_H
#define FEJUMBOBIO_H

#include "common/frontend/fescreen.h"

// The card of a player for the big screen. It hides itself each time it has been drawn.
class cFEJumboBio : public cFEMenuScreen {
public:
    cFEJumboBio(const char* name, bool visible, bool enabled, int x, int y, int width, int height,
                int layer);

    virtual void Draw();
    virtual void OnEnter();
};

#endif
