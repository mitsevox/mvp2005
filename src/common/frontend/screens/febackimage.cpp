#include "common/frontend/screens/febackimage.h"

// Starts with nothing looked up or chosen.
cFEBackImage::cFEBackImage(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mShape1 = 0;
    mShape2 = 0;
    mUnk148 = 0;
    mUnk14C = 0;
    mUnk150 = 0;
    mUnk154 = 0;
    mUnk158 = 0;
    mUnk15C = 0;
    mUnk160 = 0;
    mMultiFade = 0;
    mUnk168 = 0;
}
