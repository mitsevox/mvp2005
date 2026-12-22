#include "common/frontend/screens/fefteamgoals.h"

#include "common/database/databasetablemanager.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fepictureloader.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"

extern "C" int fn_800D83A0();

// Starts with nothing looked up or chosen.
cFEFTeamGoals::cFEFTeamGoals(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk16C = 0;
}

// Hides the bar on the left.
void cFEFTeamGoals::HideLeftBar() {
    mLeftBarMlb->SetVisible(false);
}

// Another team was chosen: shows its goals.
void cFEFTeamGoals::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == Get("SG1", true)->AsSpinGroup() && mUnk148) {
        mTeam = cFESettings::FindTeam(spin->Get("TEAM", true)->AsTextList()->GetValue());
        ShowTeam();
    }
}

// Leaves the button alone.
bool cFEFTeamGoals::OnUp(int pad) {
    return false;
}

// Leaves the button alone.
bool cFEFTeamGoals::OnUpReleased(int pad) {
    return false;
}

// Leaves the button alone.
bool cFEFTeamGoals::OnDown(int pad) {
    return false;
}

// Leaves the button alone.
bool cFEFTeamGoals::OnDownReleased(int pad) {
    return false;
}

// Turns back the team of the left bar, when it can be changed, and moves up in the buttons.
bool cFEFTeamGoals::OnLeft(int pad) {
    if (mCanChangeTeam) {
        cFESpinGroup* spin = Get("SG1", true)->AsSpinGroup();
        spin->OnPrevious(true);
        mTeam = cFESettings::FindTeam(spin->Get("TEAM", true)->AsTextList()->GetValue());
        ShowTeam();
    }
    if (mUnk13C)
        Get("BUTTONS", true)->AsGridGroup()->OnUp();
    return false;
}

// Left was let go: the team and the buttons stop.
bool cFEFTeamGoals::OnLeftReleased(int pad) {
    if (mCanChangeTeam) {
        cFESpinGroup* spin = Get("SG1", true)->AsSpinGroup();
        spin->OnPreviousReleased();
        mTeam = spin->Get("TEAM", true)->AsTextList()->GetIndex();
        ShowTeam();
    }
    if (mUnk13C)
        Get("BUTTONS", true)->AsGridGroup()->OnUpReleased();
    return false;
}

// Turns on the team of the left bar, when it can be changed, and moves down in the buttons.
bool cFEFTeamGoals::OnRight(int pad) {
    if (mCanChangeTeam) {
        cFESpinGroup* spin = Get("SG1", true)->AsSpinGroup();
        spin->OnNext(true);
        mTeam = spin->Get("TEAM", true)->AsTextList()->GetIndex();
        ShowTeam();
    }
    if (mUnk13C)
        Get("BUTTONS", true)->AsGridGroup()->OnDown();
    return false;
}

// Right was let go: the team and the buttons stop.
bool cFEFTeamGoals::OnRightReleased(int pad) {
    if (mCanChangeTeam) {
        cFESpinGroup* spin = Get("SG1", true)->AsSpinGroup();
        spin->OnNextReleased();
        mTeam = cFESettings::FindTeam(spin->Get("TEAM", true)->AsTextList()->GetValue());
        ShowTeam();
    }
    if (mUnk13C)
        Get("BUTTONS", true)->AsGridGroup()->OnDownReleased();
    return false;
}

// Gives the three pictures of the screen the colours of a team.
void cFEFTeamGoals::SelectTeamShapes(int team) {
    mTeamShapes1->SelectTeam(team, false);
    mTeamShapes2->SelectTeam(team, false);
    mTeamShapes3->SelectTeam(team, false);
}

// Hides all the bars.
void cFEFTeamGoals::HideBars() {
    Get("LEFTBAR", true)->SetVisible(false);
    Get("LEFTBARMLB", true)->SetVisible(false);
    Get("SEASONBAR", true)->SetVisible(false);
    Get("MONTHLYBAR", true)->SetVisible(false);
}

// The popup about the goals was answered: goes on, and moves the counter of the team to the next
// set of goals, back to the first after the thirtieth.
void cFEFTeamGoals::OnGoalsAccepted(int choice, cFEMenuScreen* screen) {
    screen->SetUnk130(1);
    cFEManager::Get()->GoToNextScreen(screen);
    if (!fn_800D83A0()) {
        unsigned int team = lbl_8061930C->GetLabelRowWord(0);
        int goals = lbl_8061930C->ReadPayloadValueByKey(15, team);
        lbl_8061930C->WritePayloadValueByKey(15, team, goals != 29 ? goals + 1 : 0);
    }
}

// Shows the goals of another team.
void cFEFTeamGoals::Unk230(int value, int value2) {
    mUnk17C = value;
    mTeam = cFESettings::FindTeam(value2);
    ShowTeam();
}

// The buttons, and the team of the left bar when it can be changed, are lit only while the screen
// has the controller.
void cFEFTeamGoals::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    Get("BUTTONS", true)->SetHighlighted(enabled);
    if (mCanChangeTeam)
        mLeftBarMlb->Get("TEAMSG", true)->SetHighlighted(enabled);
}

// Stops loading pictures.
void cFEFTeamGoals::OnExit() {
    cFEMenuScreen::OnExit();
    cFEPictureLoader::Get()->CancelLoads();
}
