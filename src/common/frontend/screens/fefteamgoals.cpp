#include "common/frontend/screens/fefteamgoals.h"

#include "common/database/databaseemailkinds.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepictureloader.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "unk/audio.h"

// The field of an organization that holds its team at a level.
extern "C" int fn_80083FC0(int level);

// Ends the season of the franchise and gets the clubs ready for the next one.
extern "C" void fn_800A2030(cSeason* season, int);

// Gives the user another team.
extern "C" void fn_800A2188(cSeason* season, unsigned int team);

extern "C" int fn_800D83A0();

// Starts with nothing looked up or chosen.
cFEFTeamGoals::cFEFTeamGoals(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mUnk16C = 0;
}

// Offers the button that goes on, unless the screen was opened from the main menu of a franchise in
// play.
void cFEFTeamGoals::ShowNextButton(const unsigned short* text) {
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    if (!cFESettings::Get()->mData.mUnk580)
        navBar->Add(2, text, 0);
    else
        navBar->Remove(2);
}

// Page 6: the goals of the team the user is about to take, which starts as the user's own one.
void cFEFTeamGoals::ShowForChoice() {
    mUnk134 = 1;
    mUnk164 = 0;
    mUnk13C = 0;
    mUnk150 = 0;
    mUnk154 = 0;
    mUnk158 = 0;
    mUnk15C = 0;
    mUnk138 = 1;
    mUnk160 = 0;
    if (!mUnk174)
        mTeam = cFESettings::FindTeam(lbl_8061930C->GetLabelRowWord(0));
    unsigned int key = cFESettings::GetTeamKey(mTeam);
    HideBars();
    mLeftBarMlb = Get("LEFTBAR", true)->AsGroup();
    mLeftBarMlb->SetVisible(true);
    mTeamShapes1 = mLeftBarMlb->Get("TEAMLOGO", true)->AsShapeList();
    mTeamShapes1->SelectTeam(key, false);
    mTeamShapes2 = mLeftBarMlb->Get("TEAMCOLOUR", true)->AsShapeList();
    mTeamShapes2->SelectTeam(key, false);
    mTeamShapes3 = mLeftBarMlb->Get("TOP", true)->AsGroup()->Get("GRADIENT", true)->AsShapeList();
    mTeamShapes3->SelectTeam(key, false);
    ShowNextButton(lbl_8061977C->GetText(10652));
    Unk8049FC58(6);
}

// Hides the bar on the left.
void cFEFTeamGoals::HideLeftBar() {
    mLeftBarMlb->SetVisible(false);
}

// Page 2: the goals for the season that starts. The buttons stay dark until the message over them
// is closed.
void cFEFTeamGoals::ShowForNewSeason() {
    mUnk134 = 0;
    mUnk138 = 1;
    mUnk164 = 0;
    mUnk13C = 0;
    mUnk140 = 0;
    mUnk144 = 1;
    mUnk150 = 0;
    mUnk158 = 0;
    mUnk15C = 0;
    mUnk160 = 0;
    mUnk154 = 1;
    mTeam = cFESettings::FindTeam(cFESettings::Get()->mData.mUnk0B8);
    HideBars();
    mLeftBarMlb = Get("SEASONBAR", true)->AsGroup();
    mLeftBarMlb->SetVisible(true);
    mTeamShapes1 = mLeftBarMlb->Get("TEAMLOGO", true)->AsShapeList();
    mTeamShapes1->SelectTeam(cFESettings::GetTeamKey(mTeam), false);
    mUnk170 = lbl_8061930C->GetLabelRowWord(0);
    Unk8049F2E4();
    SetEnabled(false);
    Get("BUTTONS", true)->SetHighlighted(false);
    Unk8049FC58(2);
    fn_800A2188(cSeason::Get(), cFESettings::GetTeamKey(mTeam));
}

// Page 3: how the goals stand at the end of a month.
void cFEFTeamGoals::ShowForMonth() {
    mUnk134 = 0;
    mUnk138 = 1;
    mUnk164 = 0;
    mUnk13C = 0;
    mUnk140 = 0;
    mUnk144 = 1;
    mCanChangeTeam = false;
    mUnk150 = 0;
    mUnk154 = 0;
    mUnk158 = 0;
    mUnk160 = 0;
    mUnk15C = 1;
    mTeam = cFESettings::FindTeam(lbl_8061930C->GetLabelRowWord(0));
    HideBars();
    mLeftBarMlb = Get("MONTHLYBAR", true)->AsGroup();
    mLeftBarMlb->SetVisible(true);
    mTeamShapes1 = mLeftBarMlb->Get("TEAMLOGO", true)->AsShapeList();
    mTeamShapes1->SelectTeam(cFESettings::GetTeamKey(mTeam), false);
    Unk8049FC58(3);
}

// Page 7: the goals of the teams that offer the user a job.
void cFEFTeamGoals::ShowForNewJob() {
    mUnk134 = 0;
    mUnk138 = 1;
    mUnk164 = 1;
    mUnk13C = 1;
    mUnk140 = 1;
    mUnk144 = 0;
    mUnk150 = 0;
    mUnk158 = 0;
    mUnk15C = 0;
    mUnk160 = 0;
    mTeam = 0;
    mUnk154 = 1;
    HideBars();
    mLeftBarMlb = Get("LEFTBARMLB", true)->AsGroup();
    mLeftBarMlb->SetVisible(true);
    mTeamShapes1 = mLeftBarMlb->Get("TEAMLOGO", true)->AsShapeList();
    mTeamShapes1->SelectTeam(cFESettings::GetTeamKey(mTeam), false);
    Unk8049FC58(7);
}

// The user takes the team that was chosen. The first time the welcome letters and the goals of the
// owner arrive by email.
void cFEFTeamGoals::OnExited() {
    if (mCanChangeTeam) {
        unsigned int key = cFESettings::GetTeamKey(mTeam);
        int organization = fn_80075948(lbl_8061930C, key);
        fn_800A2188(cSeason::Get(), organization);
        if (!lbl_8061930C->ReadPayloadValueByKey(15, organization)) {
            int row = lbl_8061930C->ReadLookupIntByKey(55, key);
            lbl_8061930C->GetEmailInbox()->SendWelcome(1);
            if (lbl_8061930C->GetSavedGameOptions()->mUseRatingBoost == 1)
                lbl_8061930C->GetEmailInbox()->SendWelcome(0);
            lbl_8061930C->GetEmailInbox()->SendGoals(key, row);
        }
        cFESettings::Get()->mData.SetUnk600(0);
    }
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

// The number of an organization's team at the given level.
int cFEFTeamGoals::FindTeamAtLevel(int level, int organization) {
    int field = fn_80083FC0(level);
    return cFESettings::FindTeam(lbl_8061930C->ReadPayloadIntByKey(field, organization));
}

// Gives the three pictures of the screen the colours of a team.
void cFEFTeamGoals::SelectTeamShapes(int team) {
    mTeamShapes1->SelectTeam(team, false);
    mTeamShapes2->SelectTeam(team, false);
    mTeamShapes3->SelectTeam(team, false);
}

// The goals were turned down: the user may choose a team again.
void cFEFTeamGoals::StartChoice() {
    mUnk140 = 0;
    mUnk144 = 1;
    mCanChangeTeam = true;
    Unk8049E830(1);
}

// Hides all the bars.
void cFEFTeamGoals::HideBars() {
    Get("LEFTBAR", true)->SetVisible(false);
    Get("LEFTBARMLB", true)->SetVisible(false);
    Get("SEASONBAR", true)->SetVisible(false);
    Get("MONTHLYBAR", true)->SetVisible(false);
}

// The answer to the question whether to turn the job down: with the first choice the user is
// without a job, with the second the goals are asked about again.
void cFEFTeamGoals::OnRefuseAnswer(int choice, cFEMenuScreen* owner) {
    cFEFTeamGoals* screen = (cFEFTeamGoals*)owner;
    cFEScreenName name;
    switch (choice) {
    case 0:
        name = "JOBLESS";
        screen->SetUnk130(1);
        cFEManager::Get()->GoToScreen(name.mText, screen);
        break;
    case 1:
        screen->Unk8049F2E4();
        break;
    }
    screen->SetEnabled(false);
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

// Goes on: an owner hires the staff next, a manager goes back to the page the screen started with.
void cFEFTeamGoals::OnNavBar(int command, int pad) {
    if (!command) {
        if (cFESettings::Get()->IsOwner()) {
            cFEScreenName name;
            name = "STAFF";
            cFEManager::Get()->GoToScreen(name.mText, this);
        } else {
            FrontendAudio::Get()->Play(163);
            if (mUnk174 == 1)
                Unk8049E830(6);
            else
                Unk8049E830(1);
        }
    }
}

// The time of the waiting box is over: it may close, and the season of the franchise ends.
void cFEFTeamGoals::OnWaitOver(cFEMenuScreen* screen) {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    popup->Unk2A8(0);
    popup->EndWait();
    fn_800A2030(cSeason::Get(), 1);
}
