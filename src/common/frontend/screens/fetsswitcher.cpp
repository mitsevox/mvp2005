#include "common/frontend/screens/fetsswitcher.h"

#include "common/database/teamrecords.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/screens/febackimage.h"

// The screens to pick from: each has the name of its film.
static const char* sScreenNames[] = {"TSGENERIC", "TSCELEBRATE"};

// There is nothing to set up.
cFETSSwitcher::cFETSSwitcher(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, false, enabled, x, y, width, height, layer) {}

// Keeps the picture behind the menus.
void cFETSSwitcher::Init() {
    ((cFEBackImage*)cFEManager::Get()->GetScreen("BACKIMAGE"))->SetKeepsPicture(1);
}

// Goes on at once.
void cFETSSwitcher::OnEnter() {
    cFEScreenName name;
    if (cFESettings::Get()->HasStampFlags(FE_STAMP_FLAG_SET_TO_DEFAULTS)) {
        if (cFESettings::Get()->IsFranchise())
            name = "DAILYLOOPEND";
        else
            name = "ENDTEST";
    } else {
        GetScreenName(name.mText, FindMovie());
    }
    SetQuiet(1);
    cFEManager::Get()->GoToScreen(name.mText, this);
}

// Which film it is, from FIRST_MOVIE on: a given one, or the celebration after the World Series.
int cFETSSwitcher::FindMovie() {
    int movie = cFESettings::Get()->mTestMovie;
    if (movie >= 0)
        return movie + FIRST_MOVIE;
    int celebration = FIRST_MOVIE;
    if (GetPlayoffRound(kTeamLevelMajor) == 3)
        celebration = FIRST_MOVIE + 1;
    return celebration;
}

// The screen of a film.
void cFETSSwitcher::GetScreenName(char* name, int movie) {
    strncpy(name, sScreenNames[movie - FIRST_MOVIE], 15);
    name[15] = 0;
}
