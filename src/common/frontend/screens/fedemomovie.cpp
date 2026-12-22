#include "common/frontend/screens/fedemomovie.h"

// The pointer of a controller. Nothing here uses what it returns.
extern "C" int fn_802D7EE4(int slot);

// Starts with nothing looked up or chosen.
cFEDemoMovie::cFEDemoMovie(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = -1;
}

// The pointer does nothing over a movie. It is read all the same.
bool cFEDemoMovie::CheckPointer(cFEScreen* screen) {
    fn_802D7EE4(GetId());
    return false;
}
