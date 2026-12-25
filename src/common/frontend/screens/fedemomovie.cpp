#include "common/frontend/screens/fedemomovie.h"

#include "common/frontend/femanager.h"
#include "common/frontend/femovieplayer.h"
#include "common/frontend/feutil.h"
#include "common/audio/audio.h"
#include "common/input/controllers.h"
#include "gc/exception/gameloop.h"

// The film starts in OnEnter.
cFEDemoMovie::cFEDemoMovie(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk134 = -1;
}

// Plays the film of the demo.
void cFEDemoMovie::OnEnter() {
    cFEMoviePlayer::Get()->Play(FE_MOVIE_DEMO, 0);
    cFEMoviePlayer::Get()->mOnFinished = MoveDone;
    FrontendAudio::Get()->Play(178);
}

// Accept ends the film.
bool cFEDemoMovie::OnAccept(int pad) {
    EndDemo();
    return true;
}

// Back ends the film.
bool cFEDemoMovie::OnBack(int pad) {
    EndDemo();
    return true;
}

// The pointer does nothing over a movie. It is read all the same.
bool cFEDemoMovie::CheckPointer(cFEScreen* screen) {
    GetControllerBackendWord(GetId());
    return false;
}

// Stops the film and goes back to the menus.
void cFEDemoMovie::EndDemo() {
    ReportDebugMessage("cFEDemoMovie::EndDemo()\n");
    cFEMoviePlayer::Get()->mOnFinished = 0;
    cFEMoviePlayer::Get()->Play(FE_MOVIE_NONE, 1);
    FrontendAudio::Get()->Play(177);
    ReloadMenuShapes();
    cFEManager::Get()->GoToNextScreen(this);
}

// The film has come to its end.
void cFEDemoMovie::MoveDone() {
    ReportDebugMessage("cFEDemoMovie::MoveDone() callback\n");
    ((cFEDemoMovie*)cFEManager::Get()->GetScreen("DEMOMOVIE"))->EndDemo();
}
