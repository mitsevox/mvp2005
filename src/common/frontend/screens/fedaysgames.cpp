#include "common/frontend/screens/fedaysgames.h"

#include "common/ai/general/fieldpoints.h"
#include "common/audio/audio.h"
#include "common/calendar.h"
#include "common/clamp.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/ingamestate.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/leagues.h"
#include "common/database/playoffs.h"
#include "common/database/season.h"
#include "common/database/seasoncalendar.h"
#include "common/database/teamrecords.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femeter.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/felinescorepopup.h"
#include "common/frontend/screens/fenotifiedsimprog.h"
#include "realcore/realstd/ustr.h"

#include <string.h>
#include <stdio.h>

// -1 once the games have been shown again; 0 asks for it.
int gShowGamesRequest = -1;

// Sets that mark.
static inline void SetShowGamesRequest(int value) {
    gShowGamesRequest = value;
}

// Starts with nothing looked up or chosen.
cFEDaysGames::cFEDaysGames(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mGameCount = 0;
    mGoesToGame = 0;
    mHasUserGame = 0;
    mGameGrid = 0;
    mSimProg = 0;
    mPopup = 0;
    mLevel = 4;
}

// Finds the list of games in the layout.
void cFEDaysGames::Init() {
    mGameGrid = Get("GAMEGRID", true)->AsGridGroup();
    cFEMenuScreen::Init();
}

// Forgets the games of the day.
void cFEDaysGames::ClearGames() {
    for (int i = 0; i < 18; i++)
        mGames[i] = -1;
    mGameCount = 0;
}

// Shows the games of the day at the level that the user has chosen.
void cFEDaysGames::OnEnter() {
    cFEMenuScreen::OnEnter();
    mLevel = cFESettings::Get()->mData.mUnk600;
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    ShowDate();
    PrepareSimulation();
    ShowGames(0, mLevel);
    mSimProg->SetDoneCallback(OnPartOfYearOver);
}

// Leaves when a part of the year is over: for the screen of the winner or of the end of the
// playoffs, of the end of the season for a dynasty, or for the main screen.
void cFEDaysGames::OnPartOfYearOver() {
    cFEMenuScreen* screen = (cFEMenuScreen*)cFEManager::Get()->GetScreen("DAYSGAMES");
    screen->SetUnk130(1);
    cFEScreenName name;
    if (cSeason::Get()->IsPlayoffs()) {
        if (IsWorldChampion(lbl_8061930C->GetLabelRowWord(0)))
            name = "WINNER";
        else
            name = "PLAYOFFEND";
    } else if (cSeason::Get()->IsSpringTraining()) {
        name = "BACKTOMAIN";
    } else if (cFESettings::Get()->IsDynasty()) {
        name = "SEASONEND";
    } else {
        name = "BACKTOMAIN";
    }
    cFEManager::Get()->GoToScreen(name.mText, screen);
}

// Shows the games of another level.
void cFEDaysGames::Unk230(int value, int value2) {
    mLevel = value;
    ShowGames(mGameGrid->GetRow(), mLevel);
}

// Lists the games of the day at a level, or says that there are none, and selects the given row.
void cFEDaysGames::ShowGames(int row, int level) {
    FindGames(level);
    FillGrid(level);
    if (mGameCount <= 0) {
        Get("NOGAMESTODAY", true)->SetVisible(true);
    } else {
        Get("NOGAMESTODAY", true)->SetVisible(false);
        int count = mGameGrid->GetRowCount();
        int selected = row;
        if (selected >= count)
            selected = count - 1;
        mGameGrid->SetSelection(selected, 0);
        OnGridMove(mGameGrid);
    }
    UpdateNavBar();
    mGameGrid->SetHighlighted(true);
}

// Looks up the games that are played on the day at a level, and whether the user's club plays in
// one of them.
void cFEDaysGames::FindGames(int level) {
    ClearGames();
    PackedCalendarDate date = cFESettings::Get()->mData.mDate;
    cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
    int day = GetDayNumber(date);
    mGameCount = calendar->ListGames(day, mGames, MAX_GAMES, cFESettings::Get()->mData.mUnk600);
    unsigned int team = GetAffiliate(lbl_8061930C->GetLabelRowWord(0), level);
    mHasUserGame = 0;
    for (int i = 0; i < mGameCount; i++) {
        if (calendar->IsTeamInGame(level, mGames[i], team) == 1) {
            mHasUserGame = 1;
            break;
        }
    }
    mGameGrid->SetRowCount(mGameCount, 0);
}

// Always true.
bool cFEDaysGames::Unk80450C44() {
    return true;
}

// Finds the popup that plays the games and the one that asks, and hides both.
void cFEDaysGames::PrepareSimulation() {
    if (!mSimProg) {
        mSimProg = (cFENotifiedSimProg*)cFEManager::Get()->FindScreen("NOTIFIEDSIMPROG");
        mSimProg->SetEndCallback(OnSimulationDone);
    }
    mSimProg->SetVisible(false);
    mSimProg->SetEnabled(false);
    mPopup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    mPopup->SetEnabled(false);
    mPopup->SetVisible(false);
}

// The bar at the top follows this screen. The selected game is lit only while the screen has the
// controller.
void cFEDaysGames::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    cFEManager::Get()->GetScreen("FTOPBAR")->SetEnabled(enabled);
    if (enabled)
        mGameGrid->SetHighlighted(true);
    else
        mGameGrid->SetHighlighted(false);
}

// Shows or hides the date and its shadow.
void cFEDaysGames::SetDateVisible(bool visible) {
    Get("DATE", true)->AsText()->SetVisible(visible);
    Get("DATESHADOW", true)->AsText()->SetVisible(visible);
}

// Writes the day into the date and its shadow.
void cFEDaysGames::UpdateDate() {
    unsigned short text[32];
    cFEText* date = Get("DATE", true)->AsText();
    cFEText* shadow = Get("DATESHADOW", true)->AsText();
    PackedCalendarDate day = cFESettings::Get()->mData.mDate;
    FormatDate(&day, text, FEDATE_WEEKDAY);
    date->SetText(text);
    shadow->SetText(text);
}

// Shows the day the games are played on.
void cFEDaysGames::ShowDate() {
    SetDateVisible(true);
    UpdateDate();
}

// Puts back the buttons that the navigation bar had before.
void cFEDaysGames::RestoreNavBar(cFEMenuScreen* owner) {
    ((cFEDaysGames*)owner)->mNavBar->Restore();
}

// Offers what can be done with the games: play or simulate them while the last one is still to be
// played, and the result of the selected one once it is over.
void cFEDaysGames::UpdateNavBar() {
    mNavBar->Attach(this);
    mNavBar->AddBack(COMMAND_BACK);
    if (mGameCount > 0 && !lbl_8061930C->IsGamePlayed(mGames[mGameCount - 1], mLevel))
        mNavBar->Add(0, 14310, COMMAND_ASK);
    else
        mNavBar->Remove(0);
    int row = mGameGrid->GetRow();
    if (mGames[row] != -1 && lbl_8061930C->IsGamePlayed(mGames[row], mLevel))
        mNavBar->Add(3, 10199, COMMAND_SHOW_SCORE);
    else
        mNavBar->Remove(3);
    if (mHasUserGame)
        mNavBar->Add(2, 9203, COMMAND_FIND_USER_GAME);
    else
        mNavBar->Remove(2);
}

// Moves up in the list of games.
bool cFEDaysGames::OnUp(int pad) {
    mGameGrid->OnUp();
    return true;
}

// Up was let go: the list of games stops scrolling.
bool cFEDaysGames::OnUpReleased(int pad) {
    mGameGrid->OnUpReleased();
    return true;
}

// Moves down in the list of games.
bool cFEDaysGames::OnDown(int pad) {
    mGameGrid->OnDown();
    return true;
}

// Down was let go: the list of games stops scrolling.
bool cFEDaysGames::OnDownReleased(int pad) {
    mGameGrid->OnDownReleased();
    return true;
}

// Shows the games in the rows that are on the screen. In the playoffs a series can end while the
// screen is up, so the games are looked up again.
void cFEDaysGames::FillGrid(int level) {
    if (GetPlayoffRound(level) >= 0) {
        int row = mGameGrid->GetRow();
        FindGames(level);
        int last = MAX(mGameGrid->GetRowCount() - 1, 0);
        int selected = MIN(row, last);
        mGameGrid->SetSelection(selected, 0);
    }
    int count = MIN(mGameCount, mGameGrid->GetCellRowCount());
    for (int i = 0; i < count; i++)
        ShowGame(mGameGrid->GetCell(i, 0)->AsGroup(), mGames[i], level);
}

// Shows a game in its row: both teams, and when it starts or that it is over.
void cFEDaysGames::ShowGame(cFEGroup* row, unsigned int game, int level) {
    ShowTeam(row->Get("AWAY", true)->AsGroup(), TEAM_AWAY, game, level);
    ShowTeam(row->Get("HOME", true)->AsGroup(), TEAM_HOME, game, level);
    if (lbl_8061930C->IsGamePlayed(game, level)) {
        row->Get("TIME", true)->AsText()->SetTextId(3317);
    } else {
        unsigned short text[12];
        HoursAndMinutes time = MinutesToHoursAndMinutes(lbl_8061930C->GetGameTime(game, level));
        FormatTime(&time, text);
        row->Get("TIME", true)->AsText()->SetText(text);
    }
}

// Shows one team of a game: its logo and name, and the runs it scored. Before the game its record,
// its strength and its starting pitcher with what he has won and lost show in place of the runs.
void cFEDaysGames::ShowTeam(cFEGroup* group, int side, unsigned int game, int level) {
    char text[32];
    unsigned short line[32];
    unsigned short name[32];
    unsigned short figures[16];
    cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
    int isPlayed = lbl_8061930C->IsGamePlayed(game, level);
    int isAllStarGame = calendar->FindAllStarGame(level) == game;
    unsigned int team = lbl_8061930C->GetGameTeam(game, side, level);
    cFEShapeList* logos = group->Get("LARGELOGOS", true)->AsShapeList();
    logos->SetFind(false);
    logos->SelectTeam(team, false);
    if (isPlayed) {
        group->Get("TEAM", true)->AsText()->SetTextId(GetTeamName2IdByKey(team));
        group->Get("METER", true)->SetVisible(false);
        sprintf(text, "%d", lbl_8061930C->GetGameRuns(game, side, level));
        group->Get("SCORE", true)->AsTextButton()->SetText(text);
        group->Get("SCORE", true)->SetVisible(true);
        group->Get("SP", true)->SetVisible(false);
        return;
    }
    int wins = (int)lbl_8061930C->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, team, 1);
    int losses = (int)lbl_8061930C->ReadLookupPairFloatByKey(TEAM_RECORD_LOSSES, team, 1);
    lbl_8061930C->ReadLookupTextByKey(TEAMTEXT_ABBREVIATION, team, text);
    if (isAllStarGame == 1) {
        group->Get("TEAM", true)->AsText()->SetText(text);
    } else {
        char record[24];
        sprintf(record, " (%d-%d)", wins, losses);
        strcat(text, record);
        group->Get("TEAM", true)->AsText()->SetText(text);
    }
    if (isAllStarGame) {
        group->Get("METER", true)->SetVisible(false);
    } else {
        cFEGroup* meter = group->Get("METER", true)->AsGroup();
        float strength = cSeason::Get()->GetTeamStrength(team);
        SetMeterValue(meter, strength);
        meter->SetVisible(true);
    }
    // The starting pitchers of the major leagues' all-star game are not known before the first
    // Sunday on or after May 15.
    bool areStartersKnown;
    int today = cSeason::Get()->GetCurrentDay();
    unsigned short year = GetDayDate(today).year;
    cSeasonCalendar* dates = cSeason::Get()->mCalendar;
    if (level == kTeamLevelMajor && dates->IsAllStarGame(game, kTeamLevelMajor) == 1) {
        int day = GetDayNumber(PackedCalendarDate(kSeasonDate2.day, kSeasonDate2.month, year));
        areStartersKnown = today >= FindNextGregorianWeekday(day, 0);
    } else {
        areStartersKnown = true;
    }
    if (areStartersKnown) {
        unsigned int pitcher = calendar->GetStartingPitcher(game, team, 0);
        if (!pitcher)
            USTR_strcpy(name, lbl_8061977C->GetText(6731));
        else
            FormatPlayerName(name, pitcher, FENAME_INITIAL);
        int won = pitcher ? lbl_8061930C->GetPitchingStat(PITCHING_WINS, pitcher, GetLevelStatSet(level, 1)) : 0;
        int lost = pitcher ? lbl_8061930C->GetPitchingStat(PITCHING_LOSSES, pitcher, GetLevelStatSet(level, 1)) : 0;
        sprintf(text, "(%d-%d)", won, lost);
        USTR_frombytes(figures, (const unsigned char*)text);
        USTR_substitute2(line, lbl_8061977C->GetText(9012), name, figures);
        group->Get("SP", true)->AsText()->SetText(line);
        group->Get("SP", true)->SetVisible(true);
        group->Get("SCORE", true)->SetVisible(false);
    } else {
        group->Get("SP", true)->SetVisible(false);
        group->Get("SCORE", true)->SetVisible(false);
    }
}

// Asks for the games to be shown again, with their results.
void cFEDaysGames::OnSimulationDone(int cancelled, int value) {
    SetShowGamesRequest(0);
}

// The answer to the question what to do with the games: play the user's own once the days before are
// done, or simulate them all.
void cFEDaysGames::OnPlayAnswer(int choice, cFEMenuScreen* owner) {
    cFEDaysGames* screen = (cFEDaysGames*)cFEManager::Get()->FindScreen("DAYSGAMES");
    switch (choice) {
    case 0:
        screen->OnNavBar(COMMAND_PLAY, 0);
        break;
    case 1:
        screen->OnNavBar(COMMAND_SIMULATE, 0);
        break;
    case 2:
        break;
    }
}

// Shows the games again when that was asked for, and goes to the game once one is to be played.
void cFEDaysGames::Unk240() {
    if (!gShowGamesRequest) {
        gShowGamesRequest = -1;
        ShowGames(mGameGrid->GetRow(), mLevel);
        if (mGoesToGame) {
            cFEScreenName name;
            name = "PLAY";
            cFEManager::Get()->GoToScreen(name.mText, this);
        }
    }
}

// Another game was selected: the navigation bar offers what can be done with it.
void cFEDaysGames::OnGridMove(cFEGridGroup* grid) {
    if (grid == mGameGrid)
        UpdateNavBar();
}

// Goes back, plays or simulates the games of the day, selects another game in the list that the
// user's club plays in, or shows the score of the selected game.
void cFEDaysGames::OnNavBar(int command, int pad) {
    switch (command) {
    case COMMAND_BACK:
        cFEManager::Get()->GoToNextScreen(this);
        break;
    case COMMAND_ASK:
        mPopup->Set(this, OnPlayAnswer, Unk80450C44, 0, 3, -1, 1, 6406, 6402, 9951, 0, 0, 0);
        mPopup->Open();
        break;
    case COMMAND_PLAY:
        mSimProg->PlayToDay(GetDayNumber(cFESettings::Get()->mData.mDate), 1, 0, 0, -1);
        mGoesToGame = 1;
        break;
    case COMMAND_SIMULATE:
        mSimProg->PlayPastDay(GetDayNumber(cFESettings::Get()->mData.mDate), 1, 0, 0, -1);
        break;
    case COMMAND_FIND_USER_GAME: {
        unsigned int organization = lbl_8061930C->GetLabelRowWord(0);
        int field = GetLevelTeamField(mLevel);
        unsigned int team = lbl_8061930C->ReadPayloadIntByKey(field, organization);
        cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
        FrontendAudio::Get()->Play(163);
        int row = mGameGrid->GetRow();
        for (int i = 0; i < mGameCount; i++) {
            if (i != row && calendar->IsTeamInGame(mLevel, mGames[i], team) == 1) {
                mGameGrid->SetSelection(i, 0);
                break;
            }
        }
        break;
    }
    case COMMAND_SHOW_SCORE: {
        mNavBar->Save();
        FrontendAudio::Get()->Play(157);
        cFELineScorePopup* score = (cFELineScorePopup*)cFEManager::Get()->GetScreen("LINESCOREPOPUP");
        score->Open(this, mGames[mGameGrid->GetRow()], mLevel, RestoreNavBar);
        break;
    }
    }
}
