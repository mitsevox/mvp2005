#include "common/frontend/screens/fedemomovie.h"

#include "common/frontend/femovieplayer.h"
#include "common/audio/audio.h"

// The pointer of a controller. Nothing here uses what it returns.
extern "C" int fn_802D7EE4(int slot);

// Starts with nothing looked up or chosen.
cFEDemoMovie::cFEDemoMovie(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = -1;
}

// Plays the film of the demo.
void cFEDemoMovie::OnEnter() {
    cFEMoviePlayer::Get()->Play(13, 0);
    cFEMoviePlayer::Get()->mOnFinished = MoveDone;
    FrontendAudio::Get()->Play(178);
}

// The pointer does nothing over a movie. It is read all the same.
bool cFEDemoMovie::CheckPointer(cFEScreen* screen) {
    fn_802D7EE4(GetId());
    return false;
}
