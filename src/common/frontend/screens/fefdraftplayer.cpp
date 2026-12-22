#include "common/frontend/screens/fefdraftplayer.h"

#include "common/database/databaselocale.h"
#include "common/database/gamesettings.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "realcore/realstd/ustr.h"
#include "unk/audio.h"

// Undoes the choice of a mode when the screens of a new season are left.
extern "C" void fn_800E4B70(void);

// Remembers the position that was looked at.
void cFEFDraftPlayer::OnExited() {
    int position = mPositionList->GetIndex();
    cFESettings::Get()->mData.mUnk574 = position;
}

// Stops loading pictures.
void cFEFDraftPlayer::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// Runs the command that was picked on the navigation bar.
void cFEFDraftPlayer::OnNavBar(int command, int pad) {
    switch (command) {
    case 0:
        GoToPlayer();
        break;
    case 1:
        AskLeave();
        break;
    case 2:
        AskDraft();
        break;
    case 3:
        AskSign();
        break;
    case 4:
        GoToContract();
        break;
    case 5:
        Unk80461BF8();
        break;
    case 6:
        GoToOption2();
        break;
    case 7:
        Unk80461DB8();
        break;
    case 8:
        Unk80461E5C();
        break;
    }
}

// Moves up in the list that is in use.
bool cFEFDraftPlayer::OnUp(int pad) {
    mActiveGrid->OnUp();
    return true;
}

// Up was let go: the list that is in use stops scrolling.
bool cFEFDraftPlayer::OnUpReleased(int pad) {
    mActiveGrid->OnUpReleased();
    return true;
}

// Moves down in the list that is in use.
bool cFEFDraftPlayer::OnDown(int pad) {
    mActiveGrid->OnDown();
    return true;
}

// Down was let go: the list that is in use stops scrolling.
bool cFEFDraftPlayer::OnDownReleased(int pad) {
    mActiveGrid->OnDownReleased();
    return true;
}

// Goes over to the players nobody has taken yet.
bool cFEFDraftPlayer::OnLeft(int pad) {
    if (mActiveGrid != mUnsignedGrid)
        FrontendAudio::Get()->Play(155);
    SetActiveGrid(mUnsignedGrid);
    return false;
}

// Leaves the button alone.
bool cFEFDraftPlayer::OnLeftReleased(int pad) {
    return false;
}

// Goes over to the players of the team.
bool cFEFDraftPlayer::OnRight(int pad) {
    if (mActiveGrid != mTeamGrid)
        FrontendAudio::Get()->Play(156);
    SetActiveGrid(mTeamGrid);
    return false;
}

// Leaves the button alone.
bool cFEFDraftPlayer::OnRightReleased(int pad) {
    return false;
}

// Turns the team back while the list of a team is in use and the team can change, else the
// position.
bool cFEFDraftPlayer::OnPrevious(int pad) {
    if (!mTeamSpin->mEnabled || mActiveGrid == mUnsignedGrid)
        mPositionSpin->OnPrevious(true);
    else
        mTeamSpin->OnPrevious(true);
    return false;
}

// Stops what OnPrevious turned.
bool cFEFDraftPlayer::OnPreviousReleased(int pad) {
    if (!mTeamSpin->mEnabled || mActiveGrid == mUnsignedGrid)
        mPositionSpin->OnPreviousReleased();
    else
        mTeamSpin->OnPreviousReleased();
    return false;
}

// Turns the team on while the list of a team is in use and the team can change, else the position.
bool cFEFDraftPlayer::OnNext(int pad) {
    if (!mTeamSpin->mEnabled || mActiveGrid == mUnsignedGrid)
        mPositionSpin->OnNext(true);
    else
        mTeamSpin->OnNext(true);
    return false;
}

// Stops what OnNext turned.
bool cFEFDraftPlayer::OnNextReleased(int pad) {
    if (!mTeamSpin->mEnabled || mActiveGrid == mUnsignedGrid)
        mPositionSpin->OnNextReleased();
    else
        mTeamSpin->OnNextReleased();
    return false;
}

// Turns back the league, when there is one to choose.
bool cFEFDraftPlayer::OnPrevious2(int pad) {
    if (mLeagueSpin->mEnabled) {
        mLeagueSpin->OnPrevious(true);
        return true;
    }
    return false;
}

// Stops turning back the league.
bool cFEFDraftPlayer::OnPrevious2Released(int pad) {
    if (mLeagueSpin->mEnabled) {
        mLeagueSpin->OnPreviousReleased();
        return true;
    }
    return false;
}

// Turns on the league, when there is one to choose.
bool cFEFDraftPlayer::OnNext2(int pad) {
    if (mLeagueSpin->mEnabled) {
        mLeagueSpin->OnNext(true);
        return true;
    }
    return false;
}

// Stops turning on the league.
bool cFEFDraftPlayer::OnNext2Released(int pad) {
    if (mLeagueSpin->mEnabled) {
        mLeagueSpin->OnNextReleased();
        return true;
    }
    return false;
}

// A pick with the pointer: goes over to the list it is in, or runs the command to let the game
// finish the draft.
bool cFEFDraftPlayer::OnPointer(cFEElement* element, int row, int column, int value) {
    if (element == mUnsignedGrid) {
        SetActiveGrid(element);
    } else if (element == mTeamGrid) {
        SetActiveGrid(element);
    } else if (element == Get("AUTOFINISH", true)->AsGridGroup()) {
        OnNavBar(7, -1);
    }
    return false;
}

// Another player was selected: shows the panel.
void cFEFDraftPlayer::OnGridMove(cFEGridGroup* grid) {
    ShowSelectedPlayer();
}

// The answer to the question whether to let the computer finish the draft.
void cFEFDraftPlayer::OnSimulateAnswer(int choice, cFEMenuScreen* owner) {
    cFEFDraftPlayer* screen = (cFEFDraftPlayer*)owner;
    if (choice)
        screen->Unk8045FBF8();
}

// The answer to the question of the button 7. After a yes the screen goes quiet, with nobody in
// the bar of the players.
void cFEFDraftPlayer::Unk8045F974(int choice, cFEMenuScreen* owner) {
    cFEFDraftPlayer* screen = (cFEFDraftPlayer*)owner;
    if (choice == 1) {
        screen->mPlayerInfoBar->SetPlayer1(0);
        screen->mPlayerInfoBar->SetPlayer2(0);
        screen->mUnk13C = 1;
        screen->SetEnabled(false);
        cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
        navBar->SetEnabled(false);
        navBar->SetVisible(false);
    }
}

// The answer to the question whether to draft the selected player.
void cFEFDraftPlayer::OnDraftAnswer(int choice, cFEMenuScreen* owner) {
    cFEFDraftPlayer* screen = (cFEFDraftPlayer*)owner;
    if (choice == 1)
        screen->DraftPlayer(screen->GetUnsignedPlayer(screen->mUnsignedGrid->GetRow()));
}

// The answer to the question whether to leave the draft: with yes the list shows every position
// again and the screen goes back.
void cFEFDraftPlayer::OnLeaveAnswer(int choice, cFEMenuScreen* owner) {
    cFEFDraftPlayer* screen = (cFEFDraftPlayer*)owner;
    if (choice == 1) {
        fn_800E4B70();
        cFEScreenName name;
        screen->mPositionList->SetIndex(screen->mPositionList->GetCount() - 1);
        name = "BACK";
        cFESettings::Get()->mData.mUnk500 = -1;
        cFEManager::Get()->GoToScreen(name.mText, screen);
    }
}

// Does nothing.
void cFEFDraftPlayer::Unk8045FCAC() {}

// The selection in the list that is in use is lit only while the screen has the controller.
void cFEFDraftPlayer::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mActiveGrid->SetHighlighted(enabled);
}

// Hides the ratings of the team.
void cFEFDraftPlayer::HideTeamRatings() {
    mTeamRatings->SetVisible(false);
}

// The player in one row of the list of players nobody has taken yet.
int cFEFDraftPlayer::GetUnsignedPlayer(int row) {
    return mUnsignedPlayers[row];
}

// Drafts the given player for the team, or says why that is not possible.
void cFEFDraftPlayer::DraftPlayer(int player) {
    int reason = cSeason::Get()->DraftPlayer(player);
    if (reason) {
        int textId;
        switch (reason) {
        case 1:
            textId = 15730;
            break;
        case 2:
            textId = 15731;
            break;
        default:
            textId = 1001;
            break;
        }
        mPopup->Set(this, cFEPopup::IgnoreAnswer, cFEPopup::MayAlwaysStay, textId, 1, -1, 1, 9950,
                    0, 0, 0, 0, 0);
        mPopup->Open();
    }
}

// Whether the player information bar is open for one of the two lists.
int cFEFDraftPlayer::IsPlayerInfoShown() {
    return mPlayerInfoBar->GetPlayer1() || mPlayerInfoBar->GetPlayer2();
}

// Shows the given team.
void cFEFDraftPlayer::Unk230(int value, int team) {
    mTeam = team;
    Unk80460278();
    HideTeamRatings();
    Unk80460E70();
    ShowSelectedPlayer();
}

// Asks whether to leave while the draft is on, else goes straight back.
void cFEFDraftPlayer::AskLeave() {
    if (mUnk134 == 1) {
        mPopup->Set(this, OnLeaveAnswer, 0, 19868, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
        mPopup->Open();
    } else {
        cFEScreenName name;
        mPositionList->SetIndex(mPositionList->GetCount() - 1);
        name = "BACK";
        cFESettings::Get()->mData.mUnk500 = -1;
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
}

// Asks whether to draft the selected player.
void cFEFDraftPlayer::AskDraft() {
    unsigned short text[1000];
    unsigned short name[200];
    FormatPlayerName(name, mUnsignedPlayers[mUnsignedGrid->GetRow()], 1);
    USTR_substitute(text, lbl_8061977C->GetText(14545), name);
    mPopup->Set(this, cFEFDraftPlayer::OnDraftAnswer, MayNotLeave, text, 2, -1, 1,
                lbl_8061977C->GetText(1001), lbl_8061977C->GetText(1000), 0, 0, 0, 0);
    mPopup->Open();
}

// Asks whether to sign the selected player.
void cFEFDraftPlayer::AskSign() {
    unsigned short text[1000];
    unsigned short name[200];
    FormatPlayerName(name, mUnsignedPlayers[mUnsignedGrid->GetRow()], 1);
    USTR_substitute(text, lbl_8061977C->GetText(14544), name);
    mPopup->Set(this, Unk8045F760, MayNotLeave, text, 2, -1, 1, lbl_8061977C->GetText(1001),
                lbl_8061977C->GetText(1000), 0, 0, 0, 0);
    mPopup->Open();
}

// Shows the teams of the given league.
void cFEFDraftPlayer::SetLeague(int league) {
    mTeamLogos->SetLeague(league, true);
    mTeamNames->SetLeague(league, true);
    mTeam = mTeamNames->GetTeam();
}

// Does what the back button of the navigation bar does.
bool cFEFDraftPlayer::OnBack(int pad) {
    if (mUnk134 == 1) {
        OnNavBar(1, pad);
        return true;
    }
    return false;
}

// Does what command 7 of the navigation bar does.
bool cFEFDraftPlayer::OnButton4(int pad) {
    if (mUnk134 == 1) {
        OnNavBar(7, pad);
        return true;
    }
    return false;
}
