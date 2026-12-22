#include "common/frontend/screens/fedemomovie.h"

// Starts with nothing looked up or chosen.
cFEDemoMovie::cFEDemoMovie(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = -1;
}
