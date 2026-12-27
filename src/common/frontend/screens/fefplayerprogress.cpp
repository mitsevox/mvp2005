#include "common/frontend/screens/fefplayerprogress.h"

#include "common/audio/audio.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/leagues.h"
#include "common/database/playerlists.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/feplayerinfobar.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>

// Starts with nothing looked up and no players.
cFEFPlayerProgress::cFEFPlayerProgress(const char* name, bool visible, bool enabled, int x, int y,
                                       int width, int height, int layer)
    : cFESimProgress(name, visible, enabled, x, y, width, height, layer), mPlayerInfoBar(NULL),
      mSimProgress(NULL), mNavBar(NULL), mPlayerInfo(NULL), mName(NULL), mFace(NULL), mStats(NULL),
      mProgression(NULL), mTeamLogo(NULL), mOrganization(0), mSortColumn(-1),
      mSortDescending(false) {}

// Looks up the list of players and the panel for the selected one.
void cFEFPlayerProgress::Init() {
    cFEMenuScreen::Init();
    mProgression = Get("PROGRESSION", false)->AsGridGroup();
    mPlayerInfo = Get("PLAYERINFO", false)->AsGroup();
    mName = mPlayerInfo->Get("NAME", true)->AsText();
    mFace = mPlayerInfo->Get("FACE", false)->AsShape();
    mStats = mPlayerInfo->Get("STATS", true)->AsGridGroup();
    mTeamLogo = mPlayerInfo->Get("TEAMLOGO", true)->AsShapeList();
    mFace->SetVisible(false);
    cOnDemandManager::Get()->SetFileLimit(9);
}

// Starts spring training for the user's organization. The list comes when it is over.
void cFEFPlayerProgress::OnEnter() {
    cFEMenuScreen::OnEnter();
    cDatabaseTableManager* database = gDatabase;
    mSimProgress = (cFESimProgress*)cFEManager::Get()->FindScreen("SIMPROGRESS");
    mSimProgress->SetEndCallback(OnTrainingEnd);
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    mNavBar->AddAccept();
    mNavBar->Add(2, 8218, COMMAND_SORT);
    mNavBar->Add(3, 6703, COMMAND_OPEN_INFO);
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    mPlayerInfoBar->ShowPlayers(0, 0, false, STATS_THIS_YEAR, 0, 0, true, false, true, false);
    mOrganization = database->GetLabelRowWord(0);
    StartTraining();
}

// Stops loading pictures.
void cFEFPlayerProgress::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// Goes on to the next screen.
bool cFEFPlayerProgress::OnAccept(int pad) {
    FrontendAudio::Get()->Play(157);
    cFEScreenName name;
    name = "ADVANCE";
    cFEManager::Get()->GoToScreen(name.mText, this);
    return true;
}

// Opens or closes the bar with the player's details, or sorts the list.
void cFEFPlayerProgress::OnNavBar(int command, int pad) {
    switch (command) {
    case COMMAND_OPEN_INFO:
        OpenInfo();
        break;
    case COMMAND_CLOSE_INFO:
        CloseInfo();
        break;
    case COMMAND_SORT:
        SortPlayers();
        break;
    }
}

// Moves up in the list, also while the bar with the details has the controller.
bool cFEFPlayerProgress::OnUp(int pad) {
    bool isEnabled = mProgression->mEnabled;
    mProgression->SetEnabled(true);
    mProgression->OnUp();
    mProgression->SetEnabled(isEnabled);
    return true;
}

// Up was let go: the list stops scrolling.
bool cFEFPlayerProgress::OnUpReleased(int pad) {
    mProgression->OnUpReleased();
    return true;
}

// Moves down in the list, also while the bar with the details has the controller.
bool cFEFPlayerProgress::OnDown(int pad) {
    bool isEnabled = mProgression->mEnabled;
    mProgression->SetEnabled(true);
    mProgression->OnDown();
    mProgression->SetEnabled(isEnabled);
    return true;
}

// Down was let go: the list stops scrolling.
bool cFEFPlayerProgress::OnDownReleased(int pad) {
    mProgression->OnDownReleased();
    return true;
}

// Moves to the column before, for sorting.
bool cFEFPlayerProgress::OnLeft(int pad) {
    mProgression->OnLeft();
    return true;
}

// Left was let go: the columns stop scrolling.
bool cFEFPlayerProgress::OnLeftReleased(int pad) {
    mProgression->OnLeftReleased();
    return true;
}

// Moves to the next column, for sorting.
bool cFEFPlayerProgress::OnRight(int pad) {
    mProgression->OnRight();
    return true;
}

// Right was let go: the columns stop scrolling.
bool cFEFPlayerProgress::OnRightReleased(int pad) {
    mProgression->OnRightReleased();
    return true;
}

// The pointer selects a player of the list.
bool cFEFPlayerProgress::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (element == mProgression) {
        mProgression->SetSelection(row, column);
        ShowPlayer(mPlayers[row]);
        return true;
    } else {
        return false;
    }
}

// Remembers how good every player of the organization is and plays spring training.
void cFEFPlayerProgress::StartTraining() {
    cDatabaseTableManager* database = gDatabase;
    mPlayers.Clear();
    ListOrganizationPlayers(&mPlayers, mOrganization);
    unsigned int count = mPlayers.GetCount();
    for (unsigned int i = 0; i < count; i++) {
        unsigned int player = mPlayers[i];
        float overall = GetPlayerOverall(player, 0);
        mSnapshots[i].SetPlayer(player);
        mSnapshots[i].SetOverall(overall);
        mSnapshots[i].Read(database, player);
    }
    SetQuiet(1);
    mSimProgress->PlaySpringTraining();
}

// Finds what StartTraining remembered about a player. A player it does not know gets the first.
int cFEFPlayerProgress::FindSnapshot(unsigned int player) {
    for (int i = 0; i < MAX_PLAYERS; i++) {
        if (mSnapshots[i].GetPlayer() == player)
            return i;
    }
    return 0;
}

// Fills the list: every player of the organization with an arrow that tells whether the player is
// better or worse than before, and with the team, the contract and the level. What each player asks
// for in a contract is worked out again too, since it depends on how good the player is.
void cFEFPlayerProgress::ListPlayers() {
    cDatabaseTableManager* database = gDatabase;
    cSeason* season = cSeason::Get();
    mPlayers.Clear();
    ListOrganizationPlayers(&mPlayers, mOrganization);
    unsigned int count = mPlayers.GetCount();
    mProgression->SetRowCount(count, false);
    mProgression->Init();
    cPlayerDemands* demands = cSeason::Get()->GetPlayerDemands();
    for (unsigned int i = 0; i < count; i++) {
        unsigned short text[100];
        unsigned short salary[100];
        char value[104];
        unsigned int player = mPlayers[i];
        unsigned int team = database->GetPlayerTeam(player);
        float overall = GetPlayerOverall(player, 0);
        int position = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player);
        mProgression->SetCellText(i, 0, GetPositionName(position), FEELEMENT_TEXT);
        FormatPlayerName(text, player, FENAME_INITIAL);
        mProgression->SetCellText(i, 1, text, FEELEMENT_TEXT);
        float rating = GetOverallRating(overall);
        sprintf(value, "%f", rating);
        mProgression->SetCellText(i, 2, value, FEELEMENT_TEXT);
        cPlayerSnapshot* before = &mSnapshots[FindSnapshot(player)];
        if (overall > before->GetOverall())
            sprintf(value, "%d", CHANGE_BETTER);
        else if (overall < before->GetOverall())
            sprintf(value, "%d", CHANGE_WORSE);
        else
            sprintf(value, "%d", CHANGE_NONE);
        mProgression->SetCellText(i, 3, value, FEELEMENT_SHAPE_LIST);
        database->ReadLookupTextByKey(TEAMTEXT_ABBREVIATION, team, value);
        mProgression->SetCellText(i, 4, value, FEELEMENT_TEXT);
        int years = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_CONTRACT_LENGTH, player);
        FormatSalary(salary, player);
        USTR_sprintf(text, gLocale->GetText(14493), years, salary);
        mProgression->SetCellText(i, 5, text, FEELEMENT_TEXT);
        int level = GetLeagueLevel(database->ReadLookupIntByKey(TEAM_LEAGUE, team));
        mProgression->SetCellText(i, 6, gLocale->GetText(GetLevelText(level)),
                                  FEELEMENT_TEXT);
        cContract contract;
        cContract demand;
        cContract lowest;
        int role;
        demands->Ask(team, player, &contract.mSalary, &contract.mYears, &role, 0, 1);
        contract.mRole = role;
        demand.mSalary = demands->mSalary;
        demand.mYears = demands->mYears;
        demand.mRole = demands->mRole;
        lowest.mSalary = demands->mLowestSalary;
        lowest.mYears = demands->mFewestYears;
        lowest.mRole = demands->mLowestRole;
        database->SetContractAdjustments(player, &contract, &demand, &lowest);
    }
    mProgression->SetHighlighted(true);
    ShowPlayer(mPlayers[mProgression->GetRow()]);
    season->ClearStop();
}

// The button on the navigation bar opens the bar with the details, or closes it when it is open.
void cFEFPlayerProgress::UpdateInfoButton() {
    if (mPlayerInfoBar->mVisible)
        mNavBar->Add(3, 14242, COMMAND_CLOSE_INFO);
    else
        mNavBar->Add(3, 6703, COMMAND_OPEN_INFO);
}

// Writes how much a rating has changed, with a sign.
static void FormatChange(char* text, int change) {
    if (change >= 0)
        sprintf(text, "+%d", change);
    else
        sprintf(text, "%d", change);
}

// Shows a player in the panel, with how much each rating has changed. A pitcher has the pitches,
// the best one first, and the stamina.
void cFEFPlayerProgress::ShowPlayer(unsigned int player) {
    unsigned short name[100];
    cPlayerSnapshot now;
    char change[32];
    cDatabaseTableManager* database = gDatabase;
    FormatPlayerName(name, player, FENAME_NUMBER_LAST | FENAME_POSITION);
    mName->SetText(name);
    cOnDemandManager::Get()->LoadFaceByKey(mFace, player);
    cFEGroup* info = mPlayerInfo->Get("INFOGROUP", true)->AsGroup();
    ShowPlayerRatings(info, player, 2, false, true);
    int i;
    int index = FindSnapshot(player);
    now.Read(database, player);
    if (database->IsPitcher(player)) {
        cFEGridGroup* grid = info->Get("PITCHERINFOGRID", true)->AsGridGroup();
        int rows = grid->GetRowCount();
        grid->Init();
        for (i = 0; i < rows; i++) {
            int pitch = GetPitchByRank(i, player);
            if (pitch != -1) {
                int place = 0;
                while (place < rows && now.GetPitchType(place) != GetPitchType(pitch, player))
                    place++;
                int difference = now.GetRating(place) - mSnapshots[index].GetRating(place);
                FormatChange(change, difference);
                grid->SetCellText(i, 2, change, FEELEMENT_TEXT);
            }
            grid->GetCell(i, 2)->SetVisible(pitch != -1);
        }
        int difference = now.GetRating(cPlayerSnapshot::STAMINA) -
                         mSnapshots[index].GetRating(cPlayerSnapshot::STAMINA);
        cFEElement* stamina = grid->Find("STAMINA", true);
        cFEElement* number = stamina ? stamina->AsGroup()->Find("NUMBER", true) : 0;
        if (number) {
            FormatChange(change, difference);
            number->AsText()->SetText(change);
        }
    } else {
        cFEGridGroup* grid = info->Get("BATTERINFOGRID", true)->AsGridGroup();
        for (i = 0; i < cPlayerSnapshot::NUM_RATINGS; i++) {
            int difference = now.GetRating(i) - mSnapshots[index].GetRating(i);
            FormatChange(change, difference);
            grid->SetCellText(i, 2, change, FEELEMENT_TEXT);
        }
    }
    unsigned int team = database->GetPlayerTeam(player);
    mTeamLogo->SelectTeam(team, false);
    SetVisible(true);
}

// Opens the bar with the details of the selected player. The list waits meanwhile.
void cFEFPlayerProgress::OpenInfo() {
    mPlayerInfoBar->SetPlayer2(mPlayers[mProgression->GetRow()]);
    mPlayerInfoBar->SetVisible(true);
    UpdateInfoButton();
    mProgression->SetEnabled(false);
}

// Another player was selected: shows the player in the panel, and in the bar when it is open.
void cFEFPlayerProgress::OnGridMove(cFEGridGroup* grid) {
    if (grid == mProgression) {
        unsigned int player = mPlayers[grid->GetRow()];
        if (mPlayerInfoBar->GetPlayer2())
            mPlayerInfoBar->SetPlayer2(player);
        ShowPlayer(player);
    }
}

// Closes the bar with the player's details and goes back to the list.
void cFEFPlayerProgress::CloseInfo() {
    mPlayerInfoBar->SetPlayer2(0);
    mPlayerInfoBar->SetVisible(false);
    UpdateInfoButton();
    mProgression->SetEnabled(true);
    mProgression->SetHighlighted(true);
}

// Sorts the players by the selected column, and the other way around when it is asked for again.
// For the column of the positions the names are sorted first, in the opposite direction.
void cFEFPlayerProgress::SortPlayers() {
    int column = mProgression->GetColumn();
    if (column != mSortColumn) {
        mSortColumn = column;
        mSortDescending = false;
    }
    if (column == 0)
        mProgression->SortRows(1, !mSortDescending, &mPlayers);
    mProgression->SortRows(column, mSortDescending, &mPlayers);
    mSortDescending = !mSortDescending;
    ShowPlayer(mPlayers[mProgression->GetRow()]);
    if (mPlayerInfoBar->GetPlayer2())
        OpenInfo();
}

// Spring training is over: the screen shows what it has done.
void cFEFPlayerProgress::OnTrainingEnd(int cancelled, int value) {
    ((cFEFPlayerProgress*)cFEManager::Get()->FindScreen("FPLAYERPROGRESS"))->ListPlayers();
}

// Keeps the overall rating in thousandths.
void cPlayerSnapshot::SetOverall(float overall) {
    mOverall = overall * 1000.0f;
}

// Gives the overall rating back.
float cPlayerSnapshot::GetOverall() const {
    return mOverall * 0.001f;
}

// Stores one of the ratings.
void cPlayerSnapshot::SetRating(int index, int rating) {
    mRatings[index] = rating;
}

// Gives one of the ratings.
unsigned char cPlayerSnapshot::GetRating(int index) const {
    return mRatings[index];
}

// Stores the type of one of a pitcher's pitches.
void cPlayerSnapshot::SetPitchType(int pitch, int type) {
    mPitchTypes[pitch] = type;
}

// Gives the type of one of a pitcher's pitches.
unsigned char cPlayerSnapshot::GetPitchType(int pitch) const {
    return mPitchTypes[pitch];
}

// Reads a pitcher's pitches and stamina, or the power, contact and speed of a hitter against each
// kind of pitcher. The speed is the same against both.
void cPlayerSnapshot::Read(const cDatabaseTableManager* database, unsigned int player) {
    if (database->IsPitcher(player)) {
        for (int i = 0; i < NUM_PITCHES; i++) {
            SetRating(i, RatingToPoints(GetPitchRating(i, player)));
            SetPitchType(i, ::GetPitchType(i, player));
        }
        SetRating(STAMINA, database->ReadExtendedIntByKey(PITCHATTRIB_STAMINA, player));
    } else {
        SetRating(0, database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_POWER, player, SPLIT_LEFT));
        SetRating(1,
                  database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_CONTACT, player, SPLIT_LEFT));
        SetRating(2, database->ReadAuxiliaryIntByKey(PLAYERATTRIB_SPEED, player));
        SetRating(3, database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_POWER, player, SPLIT_RIGHT));
        SetRating(4,
                  database->ReadAuxiliarySecondaryIntByKey(LRATTRIB_CONTACT, player, SPLIT_RIGHT));
        SetRating(5, database->ReadAuxiliaryIntByKey(PLAYERATTRIB_SPEED, player));
    }
}
