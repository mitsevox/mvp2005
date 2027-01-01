#include "common/frontend/screens/feplayerspanel.h"

#include "common/assetmanager/assetmanager.h"
#include "common/audio/audio.h"
#include "common/database/databasecolumns.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/playerlists.h"
#include "common/database/playersort.h"
#include "common/database/season.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/feutil.h"
#include "realgraph/realfont/font.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>
#include <string.h>

// Starts without the parts of the layout, on the first player.
cFEPlayersPanel::cFEPlayersPanel(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEPanel(name, visible, enabled, x, y, width, height, layer)
{
    mList = 0;
    mTeamLogo = 0;
    mLeague = 0;
    mPlayer = 0;
    mRow = 1;
    mIsAgainstRight = 1;
    mInfo = 0;
}

// Finds the list of the side in the layout.
void cFEPlayersPanel::Attach(cFEScreen* screen, int isHome, unsigned int team)
{
    cFEPanel::Attach(screen, isHome, team);
    if (isHome) {
        mList = screen->GetPath("HOMETEAM/HOMEPLAYERS")->AsGridGroup();
        mTeamLogo =
            screen->GetPath("HOMETEAM/HOMELOGOS/SG/GR1/ANIMHOMELOGO/HOMELOGO")->AsShapeList();
        mInfo = screen->GetPath("HOMETEAM/HOMEPLAYERINFO")->AsGroup();
        mLeague = screen->GetPath("HOMETEAM/LEAGUESG/LEAGUE")->AsTextList();
        mSide = 1;
    } else {
        mList = screen->GetPath("AWAYTEAM/AWAYPLAYERS")->AsGridGroup();
        mTeamLogo =
            screen->GetPath("AWAYTEAM/AWAYLOGOS/SG/GR1/ANIMAWAYLOGO/AWAYLOGO")->AsShapeList();
        mInfo = screen->GetPath("AWAYTEAM/AWAYPLAYERINFO")->AsGroup();
        mLeague = screen->GetPath("AWAYTEAM/LEAGUESG/LEAGUE")->AsTextList();
        mSide = 0;
    }
    mRow = 1;
}

// Shows the picture, the name and the home runs of the player the list is on, or in the pitcher
// showdown the strikeouts. In the duel the pitchers are on the list by their strikeouts too, but
// the number that shows is their home runs. A minigame hides all of it.
void cFEPlayersPanel::ShowPlayer()
{
    cPlayerList<40> players;
    unsigned short name[100];
    char number[6];
    cDatabaseTableManager* database = gDatabase;

    int league = mLeague->GetIndex();
    mTeamLogo->SetLeague(league, false);
    unsigned int team = mTeamLogo->GetTeam();
    if (database->GetGameMode() == GAMEMODE_PITCHERSHOWDOWN
        || (database->GetGameMode() == GAMEMODE_BATTERPITCHERDUEL && mSide)
        || cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_PITCHING
        || cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_PITCHING_UNTIMED) {
        ListPitchers(&players, team);
        SortByPitchingSplit(players, PITCHING_STRIKEOUTS, STATS_THIS_YEAR, ALL_STAT_SPLITS, true);
    } else {
        ListTeamPlayers(&players, team);
        SortByBattingSplit(players, BATTING_HOME_RUNS, STATS_THIS_YEAR, ALL_STAT_SPLITS, true);
    }

    unsigned int player = players[mList->GetRow() - 1];
    FormatPlayerName(name, player, FENAME_INITIAL);
    mInfo->Get("TEXT", true)->AsGroup()->Get("NAME", false)->AsText()->SetText(name);
    cOnDemandManager::Get()->LoadFaceByKey(mInfo->Get("PORTRAIT", true)->AsShape(), player);
    mPlayer = player;
    if (cFESettings::Get()->IsMiniGame()) {
        mInfo->SetVisible(false);
    } else {
        int value;
        if (cFESettings::Get()->IsPitcherShowdown())
            value = database->GetPitchingSplitStat(PITCHING_STRIKEOUTS, mPlayer, STATS_THIS_YEAR,
                                                   ALL_STAT_SPLITS);
        else
            value = database->GetBattingSplitStat(BATTING_HOME_RUNS, mPlayer, STATS_THIS_YEAR,
                                                  ALL_STAT_SPLITS);
        sprintf(number, "%d", value);
        mInfo->Get("TEXT", true)->AsGroup()->Get("HR", true)->AsText()->SetText(number);
    }
}

// Fills the list with the club's players, the best first, and puts the title over it: strikeouts
// for the pitchers of the showdown and the duel, otherwise home runs. A minigame shows a title only
// in a franchise, and there the numbers are the points earned: for the batting game the title names
// the hand of the pitchers, for the pitching game ShowPoints makes it "PROG". A name that is too
// wide keeps only the first letter of the first name.
void cFEPlayersPanel::FillList()
{
    cPlayerList<40> players;
    cDatabaseTableManager* database = gDatabase;
    char name[100];
    char lastName[100];
    unsigned short text[40];
    float width;
    float unused;
    int value = 0;
    int row = 0;

    int league = mLeague->GetIndex();
    mTeamLogo->SetLeague(league, false);
    ListPlayers(&players);
    if (cFESettings::Get()->IsMiniGame()) {
        mList->GetPath("TOPBAR/HR")->AsText()->SetVisible(cFESettings::Get()->IsFranchise());
        mList->GetPath("TOPBAR/STRIKEOUTS")->AsText()->SetVisible(false);
        if (cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_BATTING) {
            mList->GetPath("TOPBAR/UNIQUEHRSG")
                ->AsSpinGroup()
                ->SetArrowsVisible(cFESettings::Get()->IsFranchise());
            if (mIsAgainstRight)
                mList->GetPath("TOPBAR/HR")->AsText()->SetTextId(6554);
            else
                mList->GetPath("TOPBAR/HR")->AsText()->SetTextId(6553);
        } else {
            mList->GetPath("TOPBAR/UNIQUEHRSG")->AsSpinGroup()->SetVisible(false);
        }
    } else if (database->GetGameMode() == GAMEMODE_PITCHERSHOWDOWN
               || (database->GetGameMode() == GAMEMODE_BATTERPITCHERDUEL && mSide)) {
        mList->GetPath("TOPBAR/HR")->AsText()->SetVisible(false);
        mList->GetPath("TOPBAR/STRIKEOUTS")->AsText()->SetVisible(true);
        mInfo->Get("TEXT", true)->AsGroup()->Get("HOME", true)->SetVisible(false);
        mInfo->Get("TEXT", true)->AsGroup()->Get("RUNS", true)->SetVisible(false);
        mInfo->Get("TEXT", true)->AsGroup()->Get("STRIKEOUTS", true)->SetVisible(true);
    } else {
        mList->GetPath("TOPBAR/HR")->AsText()->SetVisible(true);
        mList->GetPath("TOPBAR/STRIKEOUTS")->AsText()->SetVisible(false);
        mInfo->Get("TEXT", true)->AsGroup()->Get("HOME", true)->SetVisible(true);
        mInfo->Get("TEXT", true)->AsGroup()->Get("RUNS", true)->SetVisible(true);
        mInfo->Get("TEXT", true)->AsGroup()->Get("STRIKEOUTS", true)->SetVisible(false);
    }

    mList->SetRowCount(players.GetCount() + 1, false);
    mList->Init();
    FONT* font =
        gAssetManager->GetFont(mList->GetCell(1, 0)->Get("TB1", true)->AsTextButton()->GetFont());
    players.First();
    for (unsigned int i = 1; i < players.GetCount() + 1; ++i) {
        ++row;
        database->ReadAuxiliaryTextByKey(PLAYERTEXT_FIRSTNAME, players.Get(), name);
        database->ReadAuxiliaryTextByKey(PLAYERTEXT_LASTNAME, players.Get(), lastName);
        strcat(name, " ");
        strcat(name, lastName);
        USTR_frombytes(text, (const unsigned char*)name);
        FONT_getrect16(font, text, &unused, &unused, &width, &unused);
        if (width > 150.0f) {
            FormatPlayerName(text, players.Get(), FENAME_INITIAL);
            mList->SetCellText(row, 0, text, FEELEMENT_TEXT_BUTTON);
        } else {
            mList->SetCellText(row, 0, name, FEELEMENT_TEXT_BUTTON);
        }

        if (database->GetGameMode() == GAMEMODE_PITCHERSHOWDOWN
            || (database->GetGameMode() == GAMEMODE_BATTERPITCHERDUEL && mSide))
            value = database->GetPitchingSplitStat(PITCHING_STRIKEOUTS, players.Get(),
                                                   STATS_THIS_YEAR, ALL_STAT_SPLITS);
        else if (!cFESettings::Get()->IsFranchise() || !cFESettings::Get()->IsMiniGame())
            value = database->GetBattingSplitStat(BATTING_HOME_RUNS, players.Get(),
                                                  STATS_THIS_YEAR, ALL_STAT_SPLITS);
        if (!cFESettings::Get()->IsMiniGame()) {
            unsigned short number[8];
            unsigned short format[4];
            USTR_frombytes(format, (const unsigned char*)"%d");
            USTR_sprintf(number, format, value);
            mList->SetCellVisible(row, 1, true);
            mList->SetCellText(row, 1, number, FEELEMENT_TEXT_BUTTON);
        }
        ((cPickList<int>*)&players)->GoToNext();
    }
    if (cFESettings::Get()->IsMiniGame()) {
        ShowPoints(&players);
        mInfo->SetVisible(false);
    }
    mList->SetRowCount(row + 1, false);
}

// The club can change now, so the list starts over.
void cFEPlayersPanel::CloseBack()
{
    mList->SetVisible(false);
    mInfo->SetVisible(false);
    mRow = 1;
}

// Keeps the row, and the hand of the pitchers that the points of the batting game are against.
void cFEPlayersPanel::CloseForward()
{
    int hand = HAND_LEFT;
    mRow = mList->GetRow();
    mList->SetVisible(false);
    mInfo->SetVisible(false);
    if (mList->Get("TOPBAR", true)->AsGroup()->Get("HR", true)->AsText()->GetTextId() == 6554)
        hand = HAND_RIGHT;
    cFESettings::Get()->mData.SetPitcherHand(hand);
}

// Shows the players of the club that was chosen.
void cFEPlayersPanel::Open()
{
    mList->SetVisible(true);
    FillList();
    mList->SetRow(mRow);
    ShowPlayer();
    if (!cFESettings::Get()->IsMiniGame())
        mInfo->SetVisible(true);
    Update();
}

// The list moves up.
bool cFEPlayersPanel::OnUp(int pad)
{
    mList->OnUp();
    ShowPlayer();
    return true;
}

// The list stops.
bool cFEPlayersPanel::OnUpReleased(int pad)
{
    mList->OnUpReleased();
    ShowPlayer();
    return true;
}

// The list moves down.
bool cFEPlayersPanel::OnDown(int pad)
{
    mList->OnDown();
    ShowPlayer();
    return true;
}

// The list stops.
bool cFEPlayersPanel::OnDownReleased(int pad)
{
    mList->OnDownReleased();
    ShowPlayer();
    return true;
}

// The pointer has already moved the list.
bool cFEPlayersPanel::OnPointer(cFEElement* element, int row, int column, int value)
{
    if (element == mList)
        ShowPlayer();
    return true;
}

// Picks a player at random. The first row is not one.
void cFEPlayersPanel::OnNavBar(int command, int pad)
{
    int count = mList->GetRowCount();
    if (command == 0) {
        FrontendAudio::Get()->Play(163);
        int row = GetRandom(count - 1) + 1;
        mList->SetRow(row);
        ShowPlayer();
    }
}

// Puts what each player has earned in the minigame of spring training beside his name, which only a
// franchise keeps. For the batting game it is what he earned against right-handed or left-handed
// pitchers.
void cFEPlayersPanel::ShowPoints(cPickList<int>* players)
{
    char text[8];
    if (cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_BATTING) {
        if (mIsAgainstRight)
            mList->GetPath("TOPBAR/HR")->AsText()->SetTextId(6554);
        else
            mList->GetPath("TOPBAR/HR")->AsText()->SetTextId(6553);
    } else {
        mList->GetPath("TOPBAR/HR")->AsText()->SetText("PROG");
    }
    players->First();
    for (unsigned int row = 1; row < players->GetCount() + 1; ++row) {
        if (cFESettings::Get()->IsFranchise()) {
            int miniGame = MINIGAME_NONE;
            int hand = HAND_RIGHT;
            if (cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_BATTING) {
                miniGame = MINIGAME_BATTING;
                hand = mIsAgainstRight ? HAND_RIGHT : HAND_LEFT;
            } else if (cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_PITCHING) {
                miniGame = MINIGAME_PITCHING;
            }
            int points = GetMiniGamePoints(players->Get(), miniGame, hand);
            if (points > 0)
                sprintf(text, "+%d", points);
            else if (points < 0)
                sprintf(text, "%d", points);
            else
                strcpy(text, "0");
            mList->SetCellVisible(row, 1, true);
            mList->SetCellText(row, 1, text, FEELEMENT_TEXT_BUTTON);
        } else {
            mList->SetCellVisible(row, 1, false);
        }
        players->Step();
    }
    mList->SetHighlighted(true);
}

// Lists the players the side can pick from, the best first: the pitchers by strikeouts, the whole
// club by home runs. A franchise leaves out the injured and the suspended.
void cFEPlayersPanel::ListPlayers(cPickList<int>* players)
{
    cDatabaseTableManager* database = gDatabase;
    unsigned int team = mTeamLogo->GetTeam();
    if (database->GetGameMode() == GAMEMODE_PITCHERSHOWDOWN
        || (database->GetGameMode() == GAMEMODE_BATTERPITCHERDUEL && mSide)
        || cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_PITCHING
        || cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_PITCHING_UNTIMED) {
        ListPitchers(players, team);
        SortByPitchingSplit(*players, PITCHING_STRIKEOUTS, STATS_THIS_YEAR, ALL_STAT_SPLITS, true);
    } else {
        ListTeamPlayers(players, team);
        SortByBattingSplit(*players, BATTING_HOME_RUNS, STATS_THIS_YEAR, ALL_STAT_SPLITS, true);
    }
    if (cFESettings::Get()->IsFranchise())
        RemoveInjuredPlayers(players, 0);
}

// In the batting game the arrows over the list switch between the points against right-handed and
// against left-handed pitchers.
bool cFEPlayersPanel::OnPrevious2(int pad)
{
    if (cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_BATTING) {
        cPlayerList<40> players;
        mList->GetPath("TOPBAR/UNIQUEHRSG")->AsSpinGroup()->OnPrevious(true);
        mIsAgainstRight ^= 1;
        ListPlayers(&players);
        ShowPoints(&players);
    }
    return true;
}

// The arrows over the list stop.
bool cFEPlayersPanel::OnPrevious2Released(int pad)
{
    if (cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_BATTING)
        mList->GetPath("TOPBAR/UNIQUEHRSG")->AsSpinGroup()->OnPreviousReleased();
    return true;
}

// The same on the other side.
bool cFEPlayersPanel::OnNext2(int pad)
{
    if (cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_BATTING) {
        cPlayerList<40> players;
        mList->GetPath("TOPBAR/UNIQUEHRSG")->AsSpinGroup()->OnNext(true);
        mIsAgainstRight ^= 1;
        ListPlayers(&players);
        ShowPoints(&players);
    }
    return true;
}

// The arrows stop again.
bool cFEPlayersPanel::OnNext2Released(int pad)
{
    if (cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_BATTING)
        mList->GetPath("TOPBAR/UNIQUEHRSG")->AsSpinGroup()->OnNextReleased();
    return true;
}

// In a minigame the home run title over the list is only for a franchise, and the strikeouts title
// never shows. The arrows are for a franchise that bats too, on a side that has a user.
void cFEPlayersPanel::Update()
{
    cFEPanel::Update();
    if (cFESettings::Get()->IsMiniGame()) {
        mList->GetPath("TOPBAR/HR")->AsText()->SetVisible(cFESettings::Get()->IsFranchise());
        mList->GetPath("TOPBAR/STRIKEOUTS")->AsText()->SetVisible(false);
        if (cFESettings::Get()->GetStamp() == FE_STAMP_MINIGAME_BATTING && mController != -1
            && mController != 5)
            mList->GetPath("TOPBAR/UNIQUEHRSG")
                ->AsSpinGroup()
                ->SetVisible(cFESettings::Get()->IsFranchise());
        else
            mList->GetPath("TOPBAR/UNIQUEHRSG")->AsSpinGroup()->SetVisible(false);
    }
}
