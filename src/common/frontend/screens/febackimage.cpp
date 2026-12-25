#include "common/frontend/screens/febackimage.h"

#include "common/frontend/femanager.h"
#include "common/frontend/ondemandmanager.h"

#include <string.h>

// The name of the picture that stood behind the menus last.
char gLastBackground[16] = "";

// Starts with nothing looked up or chosen.
cFEBackImage::cFEBackImage(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mShape1 = 0;
    mShape2 = 0;
    mHasNewPicture = false;
    mUnk14C = 0;
    mUnk150 = 0;
    mUnk154 = 0;
    mUnk158 = 0;
    mUnk15C = 0;
    mUnk160 = 0;
    mMultiFade = 0;
    mUnk168 = 0;
}

// Names the picture to fade to.
void cFEBackImage::SetPicture(const char* name) {
    strcpy(mPictureName, name);
    mHasNewPicture = true;
}

// While the picture is off its time stands still.
void cFEBackImage::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    if (!enabled) {
        mUnk158 = cFEManager::sFrameCount;
    } else if (mUnk158) {
        mUnk154 += cFEManager::sFrameCount - mUnk158;
        mUnk158 = 0;
    }
}

// Stops the fading and the loading of pictures.
void cFEBackImage::OnExit() {
    cFEPictureFader::Get()->Stop();
    cOnDemandManager::Get()->CancelLoads();
}
