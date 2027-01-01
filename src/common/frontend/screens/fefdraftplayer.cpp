#include "common/frontend/screens/fefdraftplayer.h"

#include "common/audio/audio.h"
#include "common/clamp.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/draft.h"
#include "common/database/freeagents.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/leagues.h"
#include "common/database/playerlists.h"
#include "common/database/playerposition.h"
#include "common/database/season.h"
#include "common/database/seasoncalendar.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/screens/feftopbar.h"
#include "common/frontend/screens/fetbplayerinfo.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>
#include <string.h>

// Starts with no team and with the parts of the screen not looked up yet.
cFEFDraftPlayer::cFEFDraftPlayer(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer), mTeam(0),
      mPitcherPotential(0), mBatterPotential(0), mNameText(0), mBatsThrowsText(0), mAgeText(0),
      mContractGroup(0), mContractText(0), mLeagueSpin(0), mAreGridsSized(false),
      mIsFranchise(true) {}

// Finds the parts of the screen and works out what it is used for: a draft, or signing players and
// letting them go. Then lists the players of the team and those it can have.
void cFEFDraftPlayer::OnEnter() {
    cFEMenuScreen::OnEnter();
    cOnDemandManager::Get()->SetFileLimit(9);
    mIsFinishing = 0;
    mIsDraftOver = 0;
    if (cFESettings::Get()->IsFranchise()) {
        if (cFESettings::Get()->mData.mFantasyDraftMode)
            mMode = MODE_FANTASY_DRAFT;
        else if (cSeason::Get()->mStop == SEASON_STOP_USER_PICK)
            mMode = MODE_ROOKIE_DRAFT;
        else if (cSeason::Get()->mStop == SEASON_STOP_FREE_AGENTS)
            mMode = MODE_FREE_AGENTS;
        else
            mMode = MODE_SEASON;
    } else {
        mMode = MODE_NO_FRANCHISE;
    }
    mIsFranchise = cFESettings::Get()->IsFranchise();
    mUnsignedGrid = Get("UNSIGNED", true)->AsGridGroup();
    mTeamGrid = Get("TEAM", true)->AsGridGroup();
    mActiveGrid = mUnsignedGrid;
    mPositionSpin = Get("POSITIONSG", true)->AsSpinGroup();
    mPositionList = Get("POSITIONTL", true)->AsTextList();
    mTeamSpin = Get("TEAMSG", true)->AsSpinGroup();
    mPopup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    mTeamRatings = Get("TEAMRATINGS", true)->AsGroup();
    mRookiePotential = Get("ROOKIEPOTENTIAL", true)->AsGroup();
    mPitcherPotential = Get("PITCHERPOTGRID", true)->AsGridGroup();
    mBatterPotential = Get("BATTERPOTGRID", true)->AsGridGroup();
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    mPlayerCount = Get("NUMPLAYERS", true)->AsText();
    mPitcherCount = Get("NUMPITCHERS", true)->AsText();
    mBank = Get("NUMBANK", true)->AsText();
    mNameText = GetPath("INFOGROUP/PERSONALINFOGR/X0Y0/NAMEPOSVAL")->AsText();
    mAgeText = GetPath("INFOGROUP/PERSONALINFOGR/X0Y1/AGEVAL")->AsText();
    mBatsThrowsText = GetPath("INFOGROUP/PERSONALINFOGR/X0Y2/BATTHROWVAL")->AsText();
    mContractGroup = GetPath("INFOGROUP/PERSONALINFOGR/X0Y3")->AsGroup();
    mContractText = GetPath("INFOGROUP/PERSONALINFOGR/X0Y3/CONTRACTVAL")->AsText();
    mTeamLogos = GetPath("SPINLIST/TEAMSG/CROPPEDLOGOS")->AsShapeList();
    mTeamNames = GetPath("SPINLIST/TEAMSG/SANFRAN")->AsTextList();
    mTeamLogos->SetExtraTeams(false);
    mTeamNames->SetExtraTeams(false);
    mTeamLogos->Clear();
    mTeamNames->Clear();
    mTeamLogos->AddTeams(true);
    mTeamNames->AddTeams(true);
    mLeagueSpin = Get("LEAGUESG", true)->AsSpinGroup();
    mLeagueList = mLeagueSpin->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList();
    unsigned int organization;
    if (mMode == MODE_NO_FRANCHISE)
        organization = gDatabase->GetOrganization(cFESettings::GetUserTeamKey());
    else
        organization = gDatabase->GetLabelRowWord(0);
    mLeagueList->Clear();
    unsigned int team = gDatabase->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
    mLeagueList->Add(16311, team);
    team = gDatabase->ReadPayloadIntByKey(ORG_TEAM_AAA, organization);
    mLeagueList->Add(16312, team);
    team = gDatabase->ReadPayloadIntByKey(ORG_TEAM_AA, organization);
    mLeagueList->Add(16313, team);
    team = gDatabase->ReadPayloadIntByKey(ORG_TEAM_A, organization);
    mLeagueList->Add(22901, team);
    if (mMode == MODE_NO_FRANCHISE) {
        mTeamSpin->SetEnabled(true);
        mTeamSpin->SetVisible(true);
        mLeagueSpin->SetEnabled(true);
        mLeagueSpin->SetVisible(true);
    } else {
        mTeamSpin->SetEnabled(false);
        mTeamSpin->SetVisible(false);
        mLeagueSpin->SetEnabled(false);
        mLeagueSpin->SetVisible(false);
    }
    mTeamNames->SetFollowsOrganization(1);
    mTeamLogos->SetFollowsOrganization(1);
    int position = cFESettings::Get()->mData.mUnk574;
    mPositionList->SetIndex(position);
    MarkEntered();
    mNavBar->Attach(this);
    if (cFESettings::Get()->IsFranchise()) {
        cFEFTopBar* topBar = (cFEFTopBar*)cFEManager::Get()->FindScreen("FTOPBAR");
        if (!IsSigning() || !cFESettings::Get()->IsFranchise())
            topBar->LockLeague(true);
        topBar->ShowTeam();
    }
    if (mMode == MODE_NO_FRANCHISE || mMode == MODE_SEASON || mMode == MODE_FREE_AGENTS ||
        mMode == MODE_FANTASY_DRAFT)
        mNavBar->AddBack(COMMAND_LEAVE);
    if (!IsSigning())
        mNavBar->Add(2, 4300, COMMAND_OPTION2);
    mTeamSpin->SetEnabled(mMode == MODE_NO_FRANCHISE);
    mTeamSpin->SetVisible(mMode == MODE_NO_FRANCHISE);
    int titleId = 9091;
    if (!IsSigning()) {
        titleId = 15500;
        if (!cSeason::Get()->GetDraft()->mIsFantasy)
            titleId = 4340;
    }
    cFEGroup* slide = Get("TITLESLIDE", true)->AsGroup();
    cFEText* title = slide->GetType(FEELEMENT_TEXT, true)->AsText();
    title->SetTextId(titleId);
    PlaceTitle(title, slide->GetType(FEELEMENT_SHAPE, true)->AsShape());
    if (IsSigning()) {
        mPlayers = &mFreeAgents;
        mFreeAgents.Clear();
        if (IsInOffseason())
            ListFreeAgents(&mFreeAgents, cSeason::Get()->GetDraftPlayers());
        else
            ListFreeAgents(&mFreeAgents, 0);
        SortByOverall(&mFreeAgents, 1);
        if (!mTeam)
            mTeam = mMode == MODE_NO_FRANCHISE ? cFESettings::GetUserTeamKey()
                                               : cFESettings::Get()->mData.GetLevelTeam();
    } else {
        mPlayers = cSeason::Get()->GetDraftPlayers();
        mTeam = gDatabase->ReadPayloadIntByKey(GetLevelTeamField(kTeamLevelMajor),
                                                  gDatabase->GetLabelRowWord(0));
        bool isUser = gDatabase->GetOrganization(mTeam) == gDatabase->GetLabelRowWord(0);
        SetEnabled(isUser);
        mNavBar->SetVisible(isUser);
        for (int i = 1; i <= 4; ++i)
            RefillTextList(
                mPitcherPotential->GetCell(i, 0)->GetType(FEELEMENT_TEXT_LIST, true)->AsTextList());
    }
    SelectTeam(mTeam);
    if (!mAreGridsSized) {
        mUnsignedGrid->SetTextCapacity(25);
        mUnsignedGrid->SetRowCount(3250, false);
        mUnsignedGrid->Init();
        mTeamGrid->SetRowCount(29, false);
        mTeamGrid->Init();
        mAreGridsSized = true;
    }
    ShowUnsignedPlayers();
    ShowTeamPlayers();
    HideTeamRatings();
    ShowSelectedPlayer();
    ShowRequirements();
    if (cFESettings::Get()->mData.mUnk500 != -1) {
        int row = cFESettings::Get()->mData.mUnk500;
        int count = mUnsignedGrid->GetRowCount();
        if (row >= count) {
            if (count > 0)
                mUnsignedGrid->SetRow(count - 1);
        } else {
            mUnsignedGrid->SetRow(row);
        }
    }
    SetActiveGrid(mActiveGrid);
    UpdateNavBar();
    bool isInOffseason = IsInOffseason();
    bool isRookieDraft = mMode == MODE_ROOKIE_DRAFT && mActiveGrid == mUnsignedGrid;
    mPlayerInfoBar->ShowPlayers(0, 0, false,
                                isInOffseason ? STATS_LAST_YEAR : STATS_THIS_YEAR, OnInfoChanged,
                                isRookieDraft, true, true, false, !mIsFranchise);
    mPositionSpin->SetEnabled(true);
    mUnsignedGrid->SetEnabled(true);
    mTeamGrid->SetEnabled(true);
    GetPath("INFOGROUP/FACE")->SetVisible(false);
    Get("AUTOFINISH", true)->SetHighlighted(false);
    Get("AUTOFINISH", true)->SetVisible(false);
}

// Follows the draft: takes the controller away while other clubs pick, shows the team whose turn it
// is, and leaves the screen once the draft is over.
void cFEFDraftPlayer::Update() {
    cFEMenuScreen::Update();
    if (IsSigning())
        return;
    cSeason* season = cSeason::Get();
    cPlayerDraft* draft = season->GetDraft();
    if (draft->IsDone()) {
        if (!cFESettings::Get()->IsOwner())
            cFESettings::Get()->mData.SetFantasyDraftMode(0);
        mIsDraftOver = 1;
        mPositionList->SetIndex(mPositionList->GetCount() - 1);
        cFESettings::Get()->mData.mUnk500 = -1;
        cFEManager::Get()->GoToNextScreen(this);
        return;
    }
    if (season->mState == SEASON_STOPPED) {
        if (mIsFinishing) {
            season->Resume(1);
            SetEnabled(false);
            mNavBar->SetVisible(false);
        } else {
            if (!mPopup->mVisible)
                SetEnabled(true);
            mNavBar->SetVisible(true);
        }
    } else {
        SetEnabled(false);
        mNavBar->SetVisible(false);
    }
    if (draft->mTurns.GetPicked() != mTeam) {
        mTeam = draft->mTurns.GetPicked();
        ShowUnsignedPlayers();
        ShowTeamPlayers();
        ShowRequirements();
        HideTeamRatings();
    }
}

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
    case COMMAND_ADVANCE:
        GoToPlayer();
        break;
    case COMMAND_LEAVE:
        AskLeave();
        break;
    case COMMAND_DRAFT:
        AskDraft();
        break;
    case COMMAND_SIGN:
        AskSign();
        break;
    case COMMAND_OFFER_CONTRACT:
        GoToContract();
        break;
    case COMMAND_RELEASE:
        AskRelease();
        break;
    case COMMAND_OPTION2:
        GoToOption2();
        break;
    case COMMAND_FINISH:
        AskFinish();
        break;
    case COMMAND_SHOW_INFO:
        TogglePlayerInfo();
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
bool cFEFDraftPlayer::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (element == mUnsignedGrid) {
        SetActiveGrid(element);
    } else if (element == mTeamGrid) {
        SetActiveGrid(element);
    } else if (element == Get("AUTOFINISH", true)->AsGridGroup()) {
        OnNavBar(COMMAND_FINISH, -1);
    }
    return false;
}

// A row was picked with the pointer: selects it and does what the button for it does.
bool cFEFDraftPlayer::OnRightClick(cFEElement* element, int cell, int row, int column) {
    if (element == mUnsignedGrid) {
        SetActiveGrid(element);
        ((cFEGridGroup*)element)->SetRow(row);
        OnNavBar(COMMAND_SHOW_INFO, GetId());
    } else if (element == mTeamGrid) {
        SetActiveGrid(element);
        ((cFEGridGroup*)element)->SetRow(row);
        OnNavBar(COMMAND_SHOW_INFO, GetId());
    }
    return false;
}

// Another player was selected: shows the player.
void cFEFDraftPlayer::OnGridMove(cFEGridGroup* grid) {
    ShowSelectedPlayer();
}

// Keeps the list in use on the column with the names and the player information bar on the selected
// player.
void cFEFDraftPlayer::OnEndFrame() {
    UpdateNavBar();
    if (mActiveGrid == mUnsignedGrid) {
        if (mActiveGrid->GetColumn() != 1)
            mActiveGrid->SetColumn(1);
    } else if (mActiveGrid == mTeamGrid) {
        if (mActiveGrid->GetColumn() != 1)
            mActiveGrid->SetColumn(1);
    }
    if (IsActivePlayerShown()) {
        if (mActiveGrid == mUnsignedGrid) {
            if (mPlayerInfoBar->GetPlayer1() != mUnsignedPlayers[mActiveGrid->GetRow()]) {
                mPlayerInfoBar->SetPlayer1(mUnsignedPlayers[mActiveGrid->GetRow()]);
                mPlayerInfoBar->ShowArrows(0, mActiveGrid->GetRowCount() > 1);
                if (!mUnsignedPlayers[mActiveGrid->GetRow()]) {
                    mPositionSpin->SetEnabled(true);
                    mActiveGrid->SetEnabled(true);
                }
            }
        } else if (mActiveGrid == mTeamGrid) {
            if (mPlayerInfoBar->GetPlayer2() != mTeamPlayers[mActiveGrid->GetRow()]) {
                mPlayerInfoBar->SetPlayer2(mTeamPlayers[mActiveGrid->GetRow()]);
                mPlayerInfoBar->ShowArrows(1, mActiveGrid->GetRowCount() > 1);
            }
        }
    }
}

// Goes on to the end of the draft when it is over, and otherwise names no screen.
void cFEFDraftPlayer::GetNextScreen(char* name) {
    if (mIsDraftOver)
        strcpy(name, "DRAFTOVER");
    else
        name[0] = 0;
}

// The answer to the question whether to let the selected player go.
void cFEFDraftPlayer::OnReleaseAnswer(int choice, cFEMenuScreen* owner) {
    cFEFDraftPlayer* screen = (cFEFDraftPlayer*)owner;
    if (choice)
        screen->ReleaseSelected();
}

// The answer to the question whether to sign the selected player. With yes the team takes the
// player for the salary and the years the player has now, outside a franchise only while the roster
// has room.
void cFEFDraftPlayer::OnSignAnswer(int choice, cFEMenuScreen* owner) {
    cFEFDraftPlayer* screen = (cFEFDraftPlayer*)owner;
    if (choice == 1) {
        cDatabaseTableManager* tables = gDatabase;
        unsigned int player = screen->GetUnsignedPlayer(screen->mUnsignedGrid->GetRow());
        unsigned int team = screen->mTeam;
        cContract contract;
        contract.mSalary =
            tables->GetSalary(tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_SALARY, player));
        contract.mYears =
            MAX(tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, player), 1);
        contract.mRole = tables->IsPitcher(player) ? 14 : 11;
        int result = SIGNING_DONE;
        if (screen->mMode == MODE_NO_FRANCHISE) {
            if (tables->CountTeamPlayers(team) < MAX_ROSTER_PLAYERS) {
                tables->AddTeamPlayer(team, player);
                if (!tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, player))
                    tables->WriteAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, player, 1);
            } else {
                result = SIGNING_ROSTER_FULL;
            }
        } else {
            result = tables->SignPlayerWithTeam(player, team, &contract, &contract, &contract);
        }
        if (result == SIGNING_DONE) {
            screen->OnExit();
            screen->OnEnter();
        } else if (result == SIGNING_ROSTER_FULL) {
            screen->mPopup->Set(screen, IgnoreAnswer, MayNotLeave, 6724, 1, -1, 1, 9950, 0, 0, 0, 0,
                                0);
            screen->mPopup->Open();
        }
    }
}

// The answer to the question whether the computer should finish the draft. After a yes the screen
// goes quiet, with nobody in the player information bar, and Update keeps the draft going.
void cFEFDraftPlayer::OnFinishAnswer(int choice, cFEMenuScreen* owner) {
    cFEFDraftPlayer* screen = (cFEFDraftPlayer*)owner;
    if (choice == 1) {
        screen->mPlayerInfoBar->SetPlayer1(0);
        screen->mPlayerInfoBar->SetPlayer2(0);
        screen->mIsFinishing = 1;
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
        StartSeasonDrafts();
        cFEScreenName name;
        screen->mPositionList->SetIndex(screen->mPositionList->GetCount() - 1);
        name = "BACK";
        cFESettings::Get()->mData.mUnk500 = -1;
        cFEManager::Get()->GoToScreen(name.mText, screen);
    }
}

// Takes the selected player off the team: outside a franchise off its roster, in one by releasing
// the player.
void cFEFDraftPlayer::ReleaseSelected() {
    cDatabaseTableManager* tables = gDatabase;
    unsigned int player = mTeamPlayers[mTeamGrid->GetRow()];
    if (mMode == MODE_NO_FRANCHISE)
        tables->RemoveTeamPlayer(mTeam, player);
    else
        tables->ReleasePlayer(player, 0);
    OnExit();
    OnEnter();
}

// Handed to the player information bar, and does nothing.
void cFEFDraftPlayer::OnInfoChanged() {}

// The selection in the list that is in use is lit only while the screen has the controller.
void cFEFDraftPlayer::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mActiveGrid->SetHighlighted(enabled);
}

// The position whose players are listed, POSITION_NONE for all of them. The list on the screen has
// center field before left field, unlike the numbers of the positions, and the pitchers come last.
int cFEFDraftPlayer::GetPosition() {
    switch (mPositionList->GetIndex()) {
    case 0:
        return POSITION_CATCHER;
    case 1:
        return POSITION_FIRST_BASE;
    case 2:
        return POSITION_SECOND_BASE;
    case 3:
        return POSITION_THIRD_BASE;
    case 4:
        return POSITION_SHORTSTOP;
    case 5:
        return POSITION_CENTER_FIELD;
    case 6:
        return POSITION_LEFT_FIELD;
    case 7:
        return POSITION_RIGHT_FIELD;
    case 8:
        return POSITION_PITCHER;
    case 10:
        return POSITION_NONE;
    case 9:
    default:
        return POSITION_RELIEVER;
    }
}

// Lists the players the team can have at the chosen position, without the ones who have been
// drafted. A free agent with an offer from the user stands out.
void cFEFDraftPlayer::ShowUnsignedPlayers() {
    mUnsignedPlayers[0] = 0;
    if (!mEnabled) {
        mUnsignedGrid->SetVisible(false);
        return;
    }
    mUnsignedGrid->SetVisible(true);
    cDatabaseTableManager* tables = gDatabase;
    int position = GetPosition();
    cPlayerDraft* draft = IsSigning() ? 0 : cSeason::Get()->GetDraft();
    unsigned int i;
    int numRows = 0;
    unsigned int count = mPlayers->GetCount();
    for (i = 0; i < count; ++i) {
        if (draft && draft->IsPicked(i))
            continue;
        int playerPosition =
            tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, (*mPlayers)[i]);
        if (position == POSITION_NONE || playerPosition == position)
            ++numRows;
    }
    mUnsignedGrid->SetRowCount(numRows, false);
    mUnsignedGrid->SetRow(0);
    int row = 0;
    for (i = 0; i < count; ++i) {
        if (draft && draft->IsPicked(i))
            continue;
        unsigned int player = (*mPlayers)[i];
        int playerPosition = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        if (position == POSITION_NONE || playerPosition == position) {
            char rating[104];
            unsigned short name[100];
            int position2 = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
            mUnsignedGrid->SetCellText(row, 0, GetPositionName(position2), FEELEMENT_TEXT);
            FormatPlayerName(name, player, FENAME_INITIAL);
            mUnsignedGrid->SetCellText(row, 1, name, FEELEMENT_TEXT);
            cFreeAgentOffers* offers = cSeason::Get()->mData.mOffers;
            mUnsignedGrid->SetCellSelected(row, 1,
                                           cSeason::Get()->IsOffseason() && IsSigning() && offers &&
                                               offers->HasOffer(player));
            float overall = GetOverallRating(GetPlayerOverall(player, 0));
            sprintf(rating, "%f", overall);
            mUnsignedGrid->SetCellText(row, 2, rating, FEELEMENT_TEXT);
            mUnsignedPlayers[row] = player;
            ++row;
        }
    }
    mUnsignedGrid->SetHighlighted(true);
    if (mActiveGrid != mUnsignedGrid)
        mUnsignedGrid->SetHighlighted(false);
    if (mPlayerInfoBar->GetPlayer1()) {
        mPlayerInfoBar->SetPlayer1(mUnsignedPlayers[mUnsignedGrid->GetRow()]);
        mPlayerInfoBar->ShowArrows(0, mUnsignedGrid->GetRowCount() > 1);
    }
}

// Shows the team and lists its players at the chosen position. In the fantasy draft all of them are
// listed, by position; otherwise the best come first.
void cFEFDraftPlayer::ShowTeamPlayers() {
    unsigned short name[400];
    char rating[104];
    cDatabaseTableManager* tables = gDatabase;
    cPickListOf<int, 250> players;
    mTeamPlayers[0] = 0;
    mTeamNames->SelectTeam(mTeam, false);
    if (cFESettings::Get()->IsFranchise()) {
        ((cFEFTopBar*)cFEManager::Get()->FindScreen("FTOPBAR"))->SetTeam(mTeam);
        GetPath("LOWERART/TEAMLOGO")->AsShapeList()->SelectTeam(mTeam, true);
    }
    unsigned int team = mTeam;
    players.Clear();
    if (GetPosition() == POSITION_NONE || mMode == MODE_FANTASY_DRAFT)
        ListTeamPlayers(&players, team);
    else
        ListTeamPlayersAtPosition(&players, team, GetPosition());
    if (mMode == MODE_FANTASY_DRAFT)
        SortByPosition(&players, 0);
    else
        SortByOverall(&players, 1);
    mTeamGrid->SetRowCount(players.GetCount(), false);
    mTeamGrid->SetRow(0);
    for (unsigned int i = 0; i < players.GetCount(); ++i) {
        unsigned int player = players.GetPicked();
        mTeamPlayers[i] = player;
        int position = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        mTeamGrid->SetCellText(i, 0, GetPositionName(position), FEELEMENT_TEXT);
        FormatPlayerName(name, player, FENAME_INITIAL);
        mTeamGrid->SetCellText(i, 1, name, FEELEMENT_TEXT);
        float overall = GetOverallRating(GetPlayerOverall(player, 0));
        sprintf(rating, "%f", overall);
        mTeamGrid->SetCellText(i, 2, rating, FEELEMENT_TEXT);
        players.Step();
    }
    mTeamGrid->SetHighlighted(true);
    if (mActiveGrid != mTeamGrid)
        mTeamGrid->SetHighlighted(false);
    if (mPlayerInfoBar->GetPlayer2()) {
        mPlayerInfoBar->SetPlayer2(mTeamPlayers[mTeamGrid->GetRow()]);
        mPlayerInfoBar->ShowArrows(1, mTeamGrid->GetRowCount() > 1);
    }
}

// Hides the ratings of the team.
void cFEFDraftPlayer::HideTeamRatings() {
    mTeamRatings->SetVisible(false);
}

// Shows the selected player: a newcomer of the yearly draft with what the scouts report, and
// anybody else with the panel of statistics and contract.
void cFEFDraftPlayer::ShowSelectedPlayer() {
    cFETbPlayerInfo* playerInfo = (cFETbPlayerInfo*)cFEManager::Get()->GetScreen("TBPLAYERINFO");
    Get("INFOGROUP", true)->SetVisible(false);
    mRookiePotential->SetVisible(false);
    playerInfo->Hide();
    bool isFranchise = cFESettings::Get()->IsFranchise();
    bool isDraft = !IsSigning();
    bool isFantasy = isDraft && cSeason::Get()->GetDraft()->mIsFantasy == 1;
    if (!mEnabled)
        return;
    int row = mActiveGrid->GetRow();
    cFEElement* element = Find("ROOKIEDRAFT", true);
    cFEGroup* rookie = element ? element->AsGroup() : 0;
    if (rookie)
        rookie->SetVisible(false);
    if (isDraft && !isFantasy) {
        if (mActiveGrid == mUnsignedGrid) {
            if (mActiveGrid->GetRowCount() > 0) {
                if (rookie)
                    rookie->SetVisible(true);
                unsigned int player = mUnsignedPlayers[row];
                if (player) {
                    cOnDemandManager::Get()->LoadFaceByKey(rookie->Get("FACE", true)->AsShape(),
                                                           player);
                    cFEPlayerInfoBar::ShowScouting(rookie, player);
                    unsigned short name[256];
                    FormatPlayerName(name, player, FENAME_NUMBER_LAST | FENAME_POSITION);
                    rookie->Get("NAME", true)->AsText()->SetText(name);
                }
            }
        } else {
            bool isOffseason = false;
            if (cSeason::Get()->IsOffseason())
                isOffseason = true;
            playerInfo->ShowPlayer(mTeamPlayers[row], !isOffseason, ALL_STAT_SPLITS, 0, 0, 0,
                                   !mIsFranchise);
        }
    } else {
        unsigned int player;
        bool isUnsigned = false;
        if (mActiveGrid == mUnsignedGrid) {
            player = mUnsignedPlayers[row];
            isUnsigned = true;
        } else {
            player = mTeamPlayers[row];
        }
        bool isOffseason = isFantasy || cSeason::Get()->IsOffseason();
        playerInfo->ShowPlayer(player, !isOffseason, ALL_STAT_SPLITS, isFranchise && !isFantasy,
                               isUnsigned, 0, !mIsFranchise);
    }
}

// Offers on the navigation bar what can be done with the selected player.
void cFEFDraftPlayer::UpdateNavBar() {
    bool isDraft = !IsSigning();
    if (mActiveGrid->GetRowCount() > 0) {
        if (IsActivePlayerShown())
            mNavBar->Add(3, 14242, COMMAND_SHOW_INFO);
        else
            mNavBar->Add(3, 6703, COMMAND_SHOW_INFO);
    } else {
        mNavBar->Remove(3);
    }
    if (isDraft) {
        if (mActiveGrid == mUnsignedGrid && mActiveGrid->GetRowCount() > 0)
            mNavBar->Add(0, 14997, COMMAND_DRAFT);
        else
            mNavBar->Remove(0);
        if (mMode == MODE_FANTASY_DRAFT) {
            Get("AUTOFINISH", true)->SetVisible(true);
            Get("AUTOFINISH", true)->SetHighlighted(false);
        } else {
            Get("AUTOFINISH", true)->SetVisible(false);
            mNavBar->AddAt(0, 4, 4310, COMMAND_FINISH);
        }
        cFEManager::Get()->SetUnusedMenuFlag(false);
    }
    bool usesBudget = cFESettings::Get()->IsOwner() ||
                      gDatabase->GetSavedGameOptions()->mUsesBudget == 1;
    bool isFranchise = cFESettings::Get()->IsFranchise();
    if (mMode == MODE_NO_FRANCHISE || (isFranchise && IsSigning() && !usesBudget)) {
        if (mActiveGrid->GetRowCount() > 0) {
            if (mActiveGrid == mUnsignedGrid)
                mNavBar->Add(0, 6725, COMMAND_SIGN);
            else
                mNavBar->Add(0, 14996, COMMAND_RELEASE);
        } else {
            mNavBar->Remove(0);
        }
    } else {
        if (mActiveGrid->GetRowCount() > 0) {
            if (isDraft) {
                if (mActiveGrid == mUnsignedGrid)
                    mNavBar->Add(0, 14997, COMMAND_DRAFT);
                else
                    mNavBar->Remove(0);
            } else {
                if (mActiveGrid == mUnsignedGrid)
                    mNavBar->Add(0, 14998, COMMAND_OFFER_CONTRACT);
                else
                    mNavBar->Add(0, 14996, COMMAND_RELEASE);
            }
        } else {
            mNavBar->Remove(0);
        }
    }
}

// Shows how many players and pitchers the team has and how many players it needs, and with a budget
// the money that is left. The yearly draft and teams without an organization have no such panel.
void cFEFDraftPlayer::ShowRequirements() {
    char number[104];
    unsigned short text[100];
    cDatabaseTableManager* tables = gDatabase;
    unsigned int team = mTeam;
    int numPlayers = tables->CountTeamPlayers(team);
    int numPitchers = tables->CountPitchers(team);
    unsigned int organization = tables->GetOrganization(team);
    bool isRookieDraft = mMode == MODE_ROOKIE_DRAFT;
    if (!organization || isRookieDraft) {
        Get("REQUIREMENTS", true)->SetVisible(false);
        return;
    }
    Get("REQUIREMENTS", true)->SetVisible(true);
    int numNeeded = MAX_ROSTER_PLAYERS;
    sprintf(number, "%d", numPlayers);
    mPlayerCount->SetText(number);
    switch (tables->GetTeamLevel(team)) {
    case kTeamLevelMajor:
        break;
    case kTeamLevelAAA:
        numNeeded = 20;
        break;
    case kTeamLevelAA:
        numNeeded = 20;
        break;
    case kTeamLevelA:
        numNeeded = 20;
        break;
    }
    USTR_sprintf(text, gLocale->GetText(20373), numNeeded);
    Get("REQUIREMENTS", true)->AsGroup()->Get("PLAYERSREQ", true)->AsText()->SetText(text);
    sprintf(number, "%d", numPitchers);
    mPitcherCount->SetText(number);
    bool usesBudget = tables->GetSavedGameOptions()->mUsesBudget == 1;
    bool isFantasy = false;
    if (IsSigning() != true)
        isFantasy = cSeason::Get()->GetDraft()->mIsFantasy == 1;
    if (cFESettings::Get()->IsFranchise() && usesBudget && !isFantasy) {
        FormatMillions(text, tables->GetMoneyLeft(organization));
        mBank->SetText(text);
        Get("BANK", true)->SetVisible(true);
    } else {
        Get("BANK", true)->SetVisible(false);
    }
    Get("BUDGETSTUFF", true)->SetVisible(false);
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

// Whether the player information bar is open for the list that is in use.
int cFEFDraftPlayer::IsActivePlayerShown() {
    if (mActiveGrid == mUnsignedGrid)
        return mPlayerInfoBar->GetPlayer1() != 0;
    if (mActiveGrid == mTeamGrid)
        return mPlayerInfoBar->GetPlayer2() != 0;
    return false;
}

// Whether the player information bar is open for one of the two lists.
bool cFEFDraftPlayer::IsPlayerInfoShown() {
    return mPlayerInfoBar->GetPlayer1() || mPlayerInfoBar->GetPlayer2();
}

// Lights the given list and makes it the one in use. The position can be changed while no player is
// shown. Outside a franchise that is so for the list of unsigned players only, and with the team's
// own list in use the team can be changed instead.
void cFEFDraftPlayer::SetActiveGrid(cFEElement* element) {
    mActiveGrid->SetHighlighted(false);
    mActiveGrid = (cFEGridGroup*)element;
    element->SetHighlighted(true);
    if (element == mTeamGrid) {
        mPlayerInfoBar->SelectSide(1, false);
        if (mMode == MODE_NO_FRANCHISE) {
            mPositionSpin->SetEnabled(false);
            mTeamSpin->SetEnabled(true);
        } else if (mMode == MODE_FANTASY_DRAFT) {
            mPositionSpin->SetEnabled(!IsPlayerInfoShown());
        }
    } else if (element == mUnsignedGrid) {
        mPlayerInfoBar->SelectSide(0, false);
        if (mMode == MODE_NO_FRANCHISE) {
            mPositionSpin->SetEnabled(!IsPlayerInfoShown());
            mTeamSpin->SetEnabled(false);
        } else if (mMode == MODE_FANTASY_DRAFT) {
            mPositionSpin->SetEnabled(!IsPlayerInfoShown());
        }
    }
    ShowSelectedPlayer();
}

// Whether the screen is for signing players and letting them go, and not for a draft.
bool cFEFDraftPlayer::IsSigning() {
    return mMode >= MODE_SEASON && mMode <= MODE_NO_FRANCHISE;
}

// Goes to the screen that the layout calls ADVANCE. The row is remembered for the way back.
void cFEFDraftPlayer::GoToPlayer() {
    cFEScreenName name;
    name = "ADVANCE";
    cFEScreenData& data = cFESettings::Get()->mData;
    data.mUnk500 = mUnsignedGrid->GetRow();
    cFEManager::Get()->GoToScreen(name.mText, this);
}

// Another position, league or team was chosen: fills the lists again.
void cFEFDraftPlayer::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mPositionSpin) {
        ShowUnsignedPlayers();
        ShowTeamPlayers();
        ShowSelectedPlayer();
    }
    if (spin == mLeagueSpin)
        SetLeague(mLeagueList->GetIndex());
    if (spin == mLeagueSpin || spin == mTeamSpin) {
        mTeam = mTeamNames->GetTeam();
        SelectTeam(mTeam);
        ShowUnsignedPlayers();
        ShowTeamPlayers();
        HideTeamRatings();
        ShowRequirements();
        ShowSelectedPlayer();
    }
}

// Shows the given team.
void cFEFDraftPlayer::OnTopBarChange(int value, int team) {
    mTeam = team;
    ShowTeamPlayers();
    HideTeamRatings();
    ShowRequirements();
    ShowSelectedPlayer();
}

// Asks whether to leave while the draft is on, else goes straight back.
void cFEFDraftPlayer::AskLeave() {
    if (mMode == MODE_FANTASY_DRAFT) {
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
    USTR_substitute(text, gLocale->GetText(14545), name);
    mPopup->Set(this, cFEFDraftPlayer::OnDraftAnswer, MayNotLeave, text, 2, -1, 1,
                gLocale->GetText(1001), gLocale->GetText(1000), 0, 0, 0, 0);
    mPopup->Open();
}

// Asks whether to sign the selected player.
void cFEFDraftPlayer::AskSign() {
    unsigned short text[1000];
    unsigned short name[200];
    FormatPlayerName(name, mUnsignedPlayers[mUnsignedGrid->GetRow()], 1);
    USTR_substitute(text, gLocale->GetText(14544), name);
    mPopup->Set(this, OnSignAnswer, MayNotLeave, text, 2, -1, 1, gLocale->GetText(1001),
                gLocale->GetText(1000), 0, 0, 0, 0);
    mPopup->Open();
}

// Goes to the screen that the layout calls ADVANCE, with the contract of the selected player.
void cFEFDraftPlayer::GoToContract() {
    int player = GetUnsignedPlayer(mUnsignedGrid->GetRow());
    cFESettings::Get()->mData.mContractPlayer = player;
    cFEScreenName name;
    name = "ADVANCE";
    cFEScreenData& data = cFESettings::Get()->mData;
    data.mUnk500 = mUnsignedGrid->GetRow();
    cFEManager::Get()->GoToScreen(name.mText, this);
}

// Asks whether to let the selected player of the team go. The question names what is left of the
// contract.
void cFEFDraftPlayer::AskRelease() {
    unsigned short text[1000];
    unsigned short name[200];
    unsigned int player = mTeamPlayers[mTeamGrid->GetRow()];
    FormatPlayerName(name, player, FENAME_INITIAL);
    USTR_substitute(text, gLocale->GetText(GetContractYearsTextId(player)), name);
    mPopup->Set(this, OnReleaseAnswer, MayNotLeave, text, 2, -1, 1, gLocale->GetText(1001),
                gLocale->GetText(1000), 0, 0, 0, 0);
    mPopup->Open();
}

// Goes to the screen that the layout calls OPTION2.
void cFEFDraftPlayer::GoToOption2() {
    cFEScreenName name;
    name = "OPTION2";
    cFEScreenData& data = cFESettings::Get()->mData;
    data.mUnk500 = mUnsignedGrid->GetRow();
    cFEManager::Get()->GoToScreen(name.mText, this);
}

// Asks whether the computer should finish the draft.
void cFEFDraftPlayer::AskFinish() {
    int textId = mMode == MODE_FANTASY_DRAFT ? 14546 : 23806;
    mPopup->Set(this, OnFinishAnswer, MayNotLeave, textId, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    mPopup->Open();
}

// Opens or closes the player information bar for the selected player.
void cFEFDraftPlayer::TogglePlayerInfo() {
    if (mActiveGrid->GetRowCount() <= 0)
        return;
    FrontendAudio::Get()->Play(163);
    if (mActiveGrid == mUnsignedGrid) {
        if (IsActivePlayerShown()) {
            mPlayerInfoBar->SetPlayer1(0);
            mPlayerInfoBar->ShowArrows(0, mUnsignedGrid->GetRowCount() > 1);
        } else {
            mPlayerInfoBar->SetPlayer1(GetUnsignedPlayer(mUnsignedGrid->GetRow()));
            mPlayerInfoBar->SelectSide(0, false);
            mPlayerInfoBar->ShowArrows(0, mActiveGrid->GetRowCount() > 1);
        }
    } else {
        if (IsActivePlayerShown()) {
            mPlayerInfoBar->SetPlayer2(0);
            mPlayerInfoBar->ShowArrows(1, mTeamGrid->GetRowCount() > 1);
        } else {
            mPlayerInfoBar->SetPlayer2(mTeamPlayers[mTeamGrid->GetRow()]);
            mPlayerInfoBar->SelectSide(1, false);
            mPlayerInfoBar->ShowArrows(1, mTeamGrid->GetRowCount() > 1);
        }
    }
    mPositionSpin->SetEnabled((mActiveGrid == mUnsignedGrid || mMode == MODE_FANTASY_DRAFT ||
                               mMode == MODE_SEASON || mMode == MODE_FREE_AGENTS ||
                               mMode == MODE_ROOKIE_DRAFT) &&
                              !IsPlayerInfoShown());
    mTeamSpin->SetEnabled(mMode == MODE_NO_FRANCHISE && mActiveGrid == mTeamGrid &&
                          !IsActivePlayerShown());
    UpdateNavBar();
}

// Shows the teams of the given league.
void cFEFDraftPlayer::SetLeague(int league) {
    mTeamLogos->SetLeague(league, true);
    mTeamNames->SetLeague(league, true);
    mTeam = mTeamNames->GetTeam();
}

// Shows the given team, and lists the teams of its organization as the leagues to choose from.
void cFEFDraftPlayer::SelectTeam(unsigned int team) {
    mTeamLogos->SelectTeam(team, true);
    mTeamNames->SelectTeam(team, true);
    GetPath("LOWERART/TEAMLOGO")->AsShapeList()->SelectTeam(team, true);
    unsigned int organization = gDatabase->GetOrganization(team);
    mLeagueList->Clear();
    unsigned int leagueTeam = gDatabase->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
    mLeagueList->Add(16311, leagueTeam);
    leagueTeam = gDatabase->ReadPayloadIntByKey(ORG_TEAM_AAA, organization);
    mLeagueList->Add(16312, leagueTeam);
    leagueTeam = gDatabase->ReadPayloadIntByKey(ORG_TEAM_AA, organization);
    mLeagueList->Add(16313, leagueTeam);
    leagueTeam = gDatabase->ReadPayloadIntByKey(ORG_TEAM_A, organization);
    mLeagueList->Add(22901, leagueTeam);
    mLeagueList->SetIndex(mLeagueList->FindTeamKey(team));
}

// Does what the back button of the navigation bar does.
bool cFEFDraftPlayer::OnBack(int pad) {
    if (mMode == MODE_FANTASY_DRAFT) {
        OnNavBar(COMMAND_LEAVE, pad);
        return true;
    }
    return false;
}

// Asks whether the computer should finish the fantasy draft.
bool cFEFDraftPlayer::OnButton4(int pad) {
    if (mMode == MODE_FANTASY_DRAFT) {
        OnNavBar(COMMAND_FINISH, pad);
        return true;
    }
    return false;
}
