#include "common/frontend/screens/fefplayorsimmulti.h"

#include "common/audio/audio.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/ingamedata/ingamestate.h"
#include "common/database/leagues.h"
#include "common/database/season.h"
#include "common/database/seasoncalendar.h"
#include "common/database/teamrecords.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/feshapelist.h"
#include "common/frontend/fetext.h"
#include "common/frontend/fetextlist.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/felinescorepopup.h"
#include "common/frontend/screens/fenotifiedsimprog.h"

#include <stdio.h>

// Starts with nothing looked up or chosen.
cFEFPlayOrSimMulti::cFEFPlayOrSimMulti(const char* name, bool visible, bool enabled, int x, int y,
                                       int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mGameCount = 0;
    mUnk138 = 0;
    mGamesToSkip = -1;
    mState = STATE_IDLE;
    mUnk1B0 = 0;
    mLastDone = -1;
    mPointed = 0;
    mPad = 0;
    mGameGrid = 0;
    mSimProg = 0;
    mNavBar = 0;
}

// Lists the games of the day and shows them, those that are over with their score. A season that had
// stopped goes on.
void cFEFPlayOrSimMulti::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFEScreen* topBar = cFEManager::Get()->GetScreen("FTOPBAR");
    topBar->SetVisible(false);
    topBar->SetEnabled(false);
    mNavBar = (cFENavBar*)cFEManager::Get()->GetScreen("NAVBAR");
    mSimProg = (cFENotifiedSimProg*)cFEManager::Get()->FindScreen("NOTIFIEDSIMPROG");
    mSimProg->SetEndCallback(OnSimulationDone);
    mSimProg->SetStopCallback(OnSimulationStopped);
    mPopup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    mGameGrid = Get("GAMEGRID", true)->AsGridGroup();
    ShowDate();
    ShowGames();
    ShowResults();
    ShowStates();
    UpdateNavBar();
    if (cSeason::Get()->mState == SEASON_STOPPED)
        cSeason::Get()->Resume(true);
}

// The season stopped because rain has moved a game to another day, or because the day to play to has
// come. The games are listed once more. One of this list that was moved keeps its place, with nothing
// to do. With none moved, the same number of games keep their levels and states; when there are
// fewer now, they take the last places and the old games stay in the first ones.
void cFEFPlayOrSimMulti::OnSimulationStopped() {
    cGameChoice old[MAX_GAMES];
    cFEFPlayOrSimMulti* screen =
        (cFEFPlayOrSimMulti*)cFEManager::Get()->FindScreen("FPLAYORSIMMULTI");
    int moved = -1;
    int game = cSeason::Get()->mMovedGame.mGame;
    int level = cSeason::Get()->mMovedGame.mLevel;
    int i;
    for (i = 0; i < screen->mGameCount; i++) {
        if (screen->mGames[i].mGame == game && screen->mGames[i].mLevel == level) {
            screen->mGames[i].mState = cGameChoice::GONE;
            moved = i;
            break;
        }
    }
    for (i = 0; i < screen->mGameCount; i++) {
        old[i].mGame = screen->mGames[i].mGame;
        old[i].mLevel = screen->mGames[i].mLevel;
        old[i].mState = screen->mGames[i].mState;
    }
    int oldCount = screen->mGameCount;
    screen->ListGames();
    if (moved == -1) {
        if (oldCount == screen->mGameCount) {
            for (i = 0; i < screen->mGameCount; i++) {
                screen->mGames[i].mLevel = old[i].mLevel;
                screen->mGames[i].mState = old[i].mState;
            }
        } else {
            int next = screen->mGameCount - 1;
            for (int i = oldCount - 1; i >= 0; i--) {
                if (next == -1) {
                    screen->mGames[i].mGame = old[i].mGame;
                    screen->mGames[i].mLevel = old[i].mLevel;
                    screen->mGames[i].mState = old[i].mState;
                } else {
                    screen->mGames[i].mGame = screen->mGames[next].mGame;
                    screen->mGames[i].mLevel = screen->mGames[next].mLevel;
                    screen->mGames[i].mState = screen->mGames[next].mState;
                    next--;
                }
            }
        }
    } else {
        for (i = oldCount - 1; i >= 0; i--) {
            if (i == moved) {
                screen->mGames[i].mGame = old[i].mGame;
                screen->mGames[i].mLevel = old[i].mLevel;
                screen->mGames[i].mState = cGameChoice::GONE;
                for (int j = 0; j < i; j++) {
                    screen->mGames[j].mGame = old[j].mGame;
                    screen->mGames[j].mLevel = old[j].mLevel;
                    screen->mGames[j].mState = old[j].mState;
                }
                break;
            }
            screen->mGames[i].mGame = screen->mGames[i - 1].mGame;
            screen->mGames[i].mLevel = screen->mGames[i - 1].mLevel;
            screen->mGames[i].mState = screen->mGames[i - 1].mState;
        }
    }
    screen->mGameCount = oldCount;
    screen->ShowStates();
}

// Works through what the user has picked: skips the games before it, then plays or simulates it, has
// the season catch up, and offers the next game. Before a game is played it also looks for the next
// one of all the levels, but does not use what it finds.
void cFEFPlayOrSimMulti::Update() {
    cFEMenuScreen::Update();
    cFEScreenName name;
    switch (mState) {
    case STATE_IDLE:
        break;
    case STATE_PLAY: {
        cDatabaseTableManager* database = gDatabase;
        unsigned int firstDay = 0xFFFFFFFF;
        unsigned int firstTime = 0xFFFFFFFF;
        for (int i = 0; i <= kTeamLevelA; i++) {
            unsigned int next = database->GetNextGame(i);
            if (next < database->CountGames(i)) {
                unsigned int day = database->GetGameDay(next, i);
                unsigned int time = database->GetGameTime(next, i);
                if (day <= firstDay && (time <= firstTime || day < firstDay)) {
                    firstDay = day;
                    firstTime = time;
                }
            }
        }
        cSeason* season = cSeason::Get();
        if (season->IsUserGame(mGames[mCurrent].mLevel) == 1)
            season->SetUpUserGame(mGames[mCurrent].mLevel, 0, 1);
        if (season->mStop != SEASON_STOP_RAINOUT) {
            cFESettings::Get()->mData.mUnk608 = mGames[mCurrent].mGame;
            cGameSettings* settings = gGameStore->GetGame(0)->GetSettings();
            int level = mGames[mCurrent].mLevel;
            int game = mGames[mCurrent].mGame;
            unsigned int team = GetAffiliate(database->GetLabelRowWord(0), level);
            cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
            if (level == kTeamLevelMajor && calendar->IsAllStarGame(game, kTeamLevelMajor))
                team = GetAllStarTeam(gDatabase->ReadLookupIntByKey(TEAM_LEAGUE, team));
            int side = cSeason::Get()->mCalendar->GetSide(level, game, team);
            int homePad = -1;
            if (side == TEAM_HOME)
                homePad = mPad;
            int awayPad = homePad == -1 ? mPad : -1;
            settings->SetController(TEAM_HOME, homePad);
            settings->SetController(TEAM_AWAY, awayPad);
            name = "SELECT_PLAY";
            cFEManager::Get()->GoToScreen(name.mText, this);
        } else {
            mGames[mCurrent].mState = cGameChoice::GONE;
            ShowNoGame(mCurrent);
            ShowStates();
            SetState(STATE_GAME_DONE);
            mGamesToSkip = 0;
            mLastDone = mCurrent;
        }
        break;
    }
    case STATE_SIMULATE:
        FrontendAudio::Get()->Play(157);
        SimulateGame(mGames[mCurrent].mLevel);
        if (mGames[mCurrent].mState == cGameChoice::OPEN) {
            ShowResult(mCurrent);
            mGames[mCurrent].mState = cGameChoice::OVER;
        } else {
            ShowNoGame(mCurrent);
        }
        ShowStates();
        mLastDone = mCurrent;
        SetState(STATE_GAME_DONE);
        break;
    case STATE_GAME_DONE:
        if (mLastDone == mGameCount - 1) {
            if (cFESettings::Get()->mData.GetDay() <= cSeason::Get()->GetCurrentDay())
                mSimProg->PlayNextGame(0, 1, 3, -1);
            mGameGrid->GetCell(mCurrent, 0)->AsGroup()->Get("CELL", true)->AsGridGroup()->SetEnabled(false);
            UpdateNavBar();
        } else {
            mSimProg->PlaySchedule(0, 0, 2, -1);
            mGameGrid->SetSelection(FindGameToPlay(), 0);
            mGameGrid->GetSelectedCell()->AsGroup()->Get("CELL", true)->AsGridGroup()->SetEnabled(true);
            mGameGrid->GetSelectedCell()->AsGroup()->Get("CELL", true)->AsGridGroup()->SetVisible(true);
            mGameGrid->GetSelectedCell()->AsGroup()->GetPath("CELL")->AsGridGroup()->SetSelection(0, 0);
        }
        ShowStates();
        mGamesToSkip--;
        mCurrent = FindGameToPlay();
        SetState(STATE_WAIT);
        break;
    case STATE_STOPPED:
        if (mLastDone == mGameCount - 1) {
            mSimProg->PlayNextGame(0, 1, 3, -1);
            mGameGrid->GetCell(mCurrent, 0)->AsGroup()->Get("CELL", true)->AsGridGroup()->SetEnabled(false);
            UpdateNavBar();
        } else {
            mSimProg->PlaySchedule(0, 0, 2, -1);
            if (FindGameToPlay() >= 0)
                mGameGrid->SetSelection(FindGameToPlay(), 0);
            mGameGrid->GetSelectedCell()->AsGroup()->Get("CELL", true)->AsGridGroup()->SetEnabled(true);
            mGameGrid->GetSelectedCell()->AsGroup()->Get("CELL", true)->AsGridGroup()->SetVisible(true);
            mGameGrid->GetSelectedCell()->AsGroup()->GetPath("CELL")->AsGridGroup()->SetSelection(0, 0);
        }
        ShowStates();
        mGamesToSkip = -1;
        mCurrent = FindGameToPlay();
        SetState(STATE_WAIT);
        break;
    case STATE_WAIT: {
        cSeason* season = cSeason::Get();
        if (season->mState == SEASON_IDLE) {
            SetState(STATE_NEXT);
        } else if (season->mState == SEASON_STOPPED) {
            if (season->GetCurrentDay() > cFESettings::Get()->mData.GetDay()) {
                SetState(STATE_NEXT);
            } else {
                switch (season->mStop) {
                case SEASON_STOP_END_OF_REGULAR_SEASON:
                case SEASON_STOP_END_OF_PLAYOFFS:
                case SEASON_STOP_END_OF_SPRING_TRAINING:
                    SetState(STATE_NEXT);
                    break;
                }
            }
        }
        break;
    }
    case STATE_SKIP_AND_SIMULATE:
        mPlaysPicked = 0;
        SetState(STATE_SIMULATE);
        break;
    case STATE_SKIP_AND_PLAY:
        mPlaysPicked = 1;
        SetState(STATE_SIMULATE);
        break;
    case STATE_NEXT:
        if (mGamesToSkip == -1)
            SetState(STATE_IDLE);
        else if (mGamesToSkip == 0)
            SetState(STATE_PICKED);
        else if (mGamesToSkip > 0)
            SetState(STATE_SIMULATE);
        else
            mGamesToSkip = -1;
        break;
    case STATE_PICKED:
        if (mPlaysPicked)
            SetState(STATE_PLAY);
        else
            SetState(STATE_SIMULATE);
        break;
    }
}

// Shows a game that rain has moved to another day: hides its time, the scores and the choice between
// playing and simulating, and writes the reason instead.
void cFEFPlayOrSimMulti::ShowNoGame(int row) {
    mGameGrid->GetCell(row, 0)
        ->AsGroup()
        ->GetPath("CELL/X0Y0/PLAY")
        ->AsTextButton()
        ->SetVisible(false);
    mGameGrid->GetCell(row, 0)
        ->AsGroup()
        ->GetPath("CELL/X1Y0/SIM")
        ->AsTextButton()
        ->SetVisible(false);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("CELL/X0Y0/SILVERFRAME")->SetVisible(false);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("CELL/X1Y0/SILVERFRAME")->SetVisible(false);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("GAME/VS")->SetVisible(false);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("GAME/TIME")->SetVisible(false);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("CELL/X0Y0/SCORE")->AsText()->SetVisible(false);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("CELL/X1Y0/SCORE")->AsText()->SetVisible(false);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("GAME/WINLOSS")->AsTextList()->SetVisible(true);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("GAME/WINLOSS")->AsTextList()->SetTextId(20293);
    mGameGrid->GetCell(row, 0)->AsGroup()->Get("CELL", true)->AsGridGroup()->SetEnabled(false);
}

// The answer to the question that comes when games before the selected one are still open: with no,
// one of the settings that OnNavBar changed is put back; with yes, those games are done first.
void cFEFPlayOrSimMulti::OnSkipAnswer(int choice, cFEMenuScreen* owner) {
    cFEFPlayOrSimMulti* screen = (cFEFPlayOrSimMulti*)owner;
    int column = screen->Get("GAMEGRID", true)
                     ->AsGridGroup()
                     ->GetSelectedCell()
                     ->Get("CELL", true)
                     ->AsGridGroup()
                     ->GetColumn();
    switch (choice) {
    case 0:
        cFESettings::Get()->mData.SetTeamLevel(screen->mOldLevel);
        break;
    case 1:
        screen->mGamesToSkip = screen->mPicked - screen->mCurrent;
        if (!column)
            screen->SetState(STATE_SKIP_AND_PLAY);
        else
            screen->SetState(STATE_SKIP_AND_SIMULATE);
        break;
    }
}

// The message was closed: the navigation bar shows this screen's buttons again.
void cFEFPlayOrSimMulti::OnPopupClosed(cFEMenuScreen* owner) {
    ((cFEFPlayOrSimMulti*)owner)->mNavBar->Restore();
}

// Offers what can be done with the selected game: play or simulate it, see its result, or nothing.
// Once no game is left to play, going on is offered beside the result.
void cFEFPlayOrSimMulti::UpdateNavBar() {
    int game = mGameGrid->GetRow();
    mNavBar->Attach(this);
    mNavBar->AddBack(COMMAND_BACK);
    mNavBar->Add(0, 16, COMMAND_PICK);
    if (mGames[game].mState == cGameChoice::OPEN) {
        mNavBar->Add(0, 16, COMMAND_PICK);
        mNavBar->Remove(3);
    } else if (mGames[game].mState == cGameChoice::OVER) {
        mNavBar->Remove(0);
        mNavBar->Add(3, 10199, COMMAND_SHOW_SCORE);
    } else if (mGames[game].mState == cGameChoice::GONE) {
        mNavBar->Remove(0);
        mNavBar->Remove(3);
    }
    if (AreAllGamesDone()) {
        mNavBar->Remove(1);
        mNavBar->Remove(4);
        mNavBar->AddAccept(COMMAND_GO_ON);
    }
}

// Whether no game is left to play.
bool cFEFPlayOrSimMulti::AreAllGamesDone() {
    for (int i = 0; i < mGameCount; i++) {
        if (mGames[i].mState == cGameChoice::OPEN)
            return false;
    }
    return true;
}

// The selection in the list of games is lit only while the screen has the controller.
void cFEFPlayOrSimMulti::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    if (enabled)
        mGameGrid->SetHighlighted(true);
    else
        mGameGrid->SetHighlighted(false);
}

// Goes back, goes on once the games are over, plays or simulates the selected game, or shows its
// score by innings. When games before the selected one are still open, the user is asked first.
void cFEFPlayOrSimMulti::OnNavBar(int command, int pad) {
    if (mState != STATE_IDLE)
        return;
    cFEScreenName name;
    cFELineScorePopup* lineScore = (cFELineScorePopup*)cFEManager::Get()->GetScreen("LINESCOREPOPUP");
    int column = mGameGrid->GetSelectedCell()->Get("CELL", true)->AsGridGroup()->GetColumn();
    int row = mGameGrid->GetRow();
    switch (command) {
    case COMMAND_BACK:
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case COMMAND_GO_ON:
        if (cSeason::Get()->IsRegularSeasonOver() && cFESettings::Get()->IsDynasty())
            name = "SEASONEND";
        else
            name = "ADV_STANDINGS";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case COMMAND_SHOW_SCORE:
        mNavBar->Save();
        FrontendAudio::Get()->Play(157);
        lineScore->Open(this, mGames[row].mGame, mGames[row].mLevel, OnPopupClosed);
        break;
    case COMMAND_PICK:
        mOldLevel = cFESettings::Get()->mData.mTeamLevel;
        cFESettings::Get()->mData.SetTeamLevel(mGames[row].mLevel);
        cFESettings::Get()->mData.mUnk608 = mGames[row].mGame;
        mCurrent = FindGameToPlay();
        mPad = pad;
        mPicked = row;
        if (row == mCurrent) {
            if (!column) {
                SetState(STATE_PLAY);
            } else {
                mGamesToSkip = 0;
                SetState(STATE_SIMULATE);
            }
        } else {
            mPopup->Set(this, OnSkipAnswer, 0, gLocale->GetText(18509), 2, -1, 1,
                        gLocale->GetText(1001), gLocale->GetText(1000), 0, 0, 0, false);
            mPopup->Open();
        }
        break;
    }
}

// The first game that is still to be played, or -1.
int cFEFPlayOrSimMulti::FindGameToPlay() {
    for (int i = 0; i < mGameCount; i++) {
        if (mGames[i].mState == cGameChoice::OPEN)
            return i;
    }
    return -1;
}

// The simulation is over. When the user has ended it, the screen starts it again and skips no more
// games; otherwise Update sees by itself that the season has stopped.
void cFEFPlayOrSimMulti::OnSimulationDone(int cancelled, int value) {
    if (cancelled)
        ((cFEFPlayOrSimMulti*)cFEManager::Get()->FindScreen("FPLAYORSIMMULTI"))->SetState(STATE_STOPPED);
}

// Simulates the next of the user's games to its end, unless rain has moved it.
void cFEFPlayOrSimMulti::SimulateGame(int level) {
    cDatabaseTableManager* database = gDatabase;
    cSeason* season = cSeason::Get();
    int first = kTeamLevelCount;
    int firstDay = -1;
    int firstTime = -1;
    for (DatabaseTeamLevel i = kTeamLevelMajor; i <= kTeamLevelA; ++i) {
        unsigned int game = database->GetNextGame(i);
        if (game < database->CountGames(i)) {
            int day = database->GetGameDay(game, i);
            int time = database->GetGameTime(game, i);
            if ((firstDay == -1 || day <= firstDay) && (firstTime == -1 || time <= firstTime || day < firstDay)) {
                first = i;
                firstDay = day;
                firstTime = time;
            }
        }
    }
    if (season->IsUserGame(first))
        season->SetUpUserGame(first, 1, 1);
    if (season->mStop != SEASON_STOP_RAINOUT) {
        season->ShowSimulatedGame();
        while (!season->SimulateHalfInning())
            ;
        season->FinishGame();
    } else {
        mGames[mCurrent].mState = cGameChoice::GONE;
    }
    cFEScreenData* data = &cFESettings::Get()->mData;
    data->mGamesToPlay--;
}

// Shows the results of the games that are over, up to the first one that is not, which is selected.
void cFEFPlayOrSimMulti::ShowResults() {
    cDatabaseTableManager* database = gDatabase;
    for (int i = 0; i < mGameCount; i++) {
        if (database->IsGamePlayed(mGames[i].mGame, mGames[i].mLevel) == 1) {
            ShowResult(i);
        } else {
            mGameGrid->SetRow(i);
            break;
        }
    }
}

// Shows a game that is over: the score in place of the choice, and whether the user's team has won.
void cFEFPlayOrSimMulti::ShowResult(int row) {
    char awayText[5];
    char homeText[5];
    cDatabaseTableManager* database = gDatabase;
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("CELL/X0Y0/PLAY")->AsTextButton()->SetVisible(false);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("CELL/X1Y0/SIM")->AsTextButton()->SetVisible(false);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("CELL/X0Y0/SILVERFRAME")->SetVisible(false);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("CELL/X1Y0/SILVERFRAME")->SetVisible(false);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("GAME/VS")->SetVisible(false);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("GAME/TIME")->SetVisible(false);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("CELL/X0Y0/SCORE")->AsText()->SetVisible(true);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("CELL/X1Y0/SCORE")->AsText()->SetVisible(true);
    int homeRuns = database->GetGameRuns(mGames[row].mGame, TEAM_HOME, mGames[row].mLevel);
    int awayRuns = database->GetGameRuns(mGames[row].mGame, TEAM_AWAY, mGames[row].mLevel);
    sprintf(awayText, "%d", awayRuns);
    sprintf(homeText, "%d", homeRuns);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("CELL/X0Y0/SCORE")->AsText()->SetText(awayText);
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("CELL/X1Y0/SCORE")->AsText()->SetText(homeText);
    unsigned int winner;
    if (homeRuns > awayRuns)
        winner = database->GetGameTeam(mGames[row].mGame, TEAM_HOME, mGames[row].mLevel);
    else
        winner = database->GetGameTeam(mGames[row].mGame, TEAM_AWAY, mGames[row].mLevel);
    unsigned int organization = database->GetLabelRowWord(0);
    bool hasWon = false;
    mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("GAME/WINLOSS")->AsTextList()->SetVisible(true);
    if (IsAllStarTeam(winner) == true) {
        unsigned int team = database->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
        hasWon = GetAllStarTeam(database->ReadLookupIntByKey(TEAM_LEAGUE, team)) == winner;
    } else if (database->GetOrganization(winner) == organization) {
        hasWon = true;
    }
    if (hasWon == true)
        mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("GAME/WINLOSS")->AsTextList()->SetTextId(6080);
    else
        mGameGrid->GetCell(row, 0)->AsGroup()->GetPath("GAME/WINLOSS")->AsTextList()->SetTextId(6017);
    mGameGrid->GetCell(row, 0)->AsGroup()->Get("CELL", true)->AsGridGroup()->SetEnabled(false);
}

// Shows the day.
void cFEFPlayOrSimMulti::ShowDate() {
    unsigned short text[32];
    cFEText* label = Get("DATE", true)->AsText();
    cFEText* shadow = Get("DATESHADOW", true)->AsText();
    PackedCalendarDate date = GetDayDate(cSeason::Get()->GetCurrentDay());
    FormatDate(&date, text, FEDATE_WEEKDAY);
    label->SetText(text);
    shadow->SetText(text);
}

// Lists the games that the user's clubs play on this day, the lowest level first, and the all-star
// game when it is due. They are then put in the order of their times.
void cFEFPlayOrSimMulti::ListGames() {
    int majorGames[MAX_LEVEL_GAMES];
    int aaaGames[MAX_LEVEL_GAMES];
    int aaGames[MAX_LEVEL_GAMES];
    int aGames[MAX_LEVEL_GAMES];
    cDatabaseTableManager* database = gDatabase;
    unsigned int organization = database->GetLabelRowWord(0);
    int day = cFESettings::Get()->mData.GetDay();
    cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
    int i;
    ClearGames();
    for (i = 0; i < MAX_LEVEL_GAMES; i++) {
        majorGames[i] = -1;
        aaaGames[i] = -1;
        aaGames[i] = -1;
        aGames[i] = -1;
    }
    unsigned int majorTeam = database->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
    unsigned int aaaTeam = database->ReadPayloadIntByKey(ORG_TEAM_AAA, organization);
    unsigned int aaTeam = database->ReadPayloadIntByKey(ORG_TEAM_AA, organization);
    unsigned int aTeam = database->ReadPayloadIntByKey(ORG_TEAM_A, organization);
    int majorCount = calendar->ListGames(day, majorGames, MAX_LEVEL_GAMES, kTeamLevelMajor);
    int aaaCount = calendar->ListGames(day, aaaGames, MAX_LEVEL_GAMES, kTeamLevelAAA);
    int aaCount = calendar->ListGames(day, aaGames, MAX_LEVEL_GAMES, kTeamLevelAA);
    int aCount = calendar->ListGames(day, aGames, MAX_LEVEL_GAMES, kTeamLevelA);
    mGameCount = 0;
    for (i = 0; i < aCount; i++) {
        if (calendar->IsTeamInGame(kTeamLevelA, aGames[i], aTeam)) {
            mGames[mGameCount].mGame = aGames[i];
            mGames[mGameCount].mLevel = kTeamLevelA;
            if (database->IsGamePlayed(aGames[i], kTeamLevelA))
                mGames[mGameCount].mState = cGameChoice::OVER;
            else
                mGames[mGameCount].mState = cGameChoice::OPEN;
            mGameCount++;
        }
    }
    for (i = 0; i < aaCount; i++) {
        if (calendar->IsTeamInGame(kTeamLevelAA, aaGames[i], aaTeam)) {
            mGames[mGameCount].mGame = aaGames[i];
            mGames[mGameCount].mLevel = kTeamLevelAA;
            if (database->IsGamePlayed(aaGames[i], kTeamLevelAA))
                mGames[mGameCount].mState = cGameChoice::OVER;
            else
                mGames[mGameCount].mState = cGameChoice::OPEN;
            mGameCount++;
        }
    }
    for (i = 0; i < aaaCount; i++) {
        if (calendar->IsTeamInGame(kTeamLevelAAA, aaaGames[i], aaaTeam)) {
            mGames[mGameCount].mGame = aaaGames[i];
            mGames[mGameCount].mLevel = kTeamLevelAAA;
            if (database->IsGamePlayed(aaaGames[i], kTeamLevelAAA))
                mGames[mGameCount].mState = cGameChoice::OVER;
            else
                mGames[mGameCount].mState = cGameChoice::OPEN;
            mGameCount++;
        }
    }
    for (i = 0; i < majorCount; i++) {
        if (calendar->IsTeamInGame(kTeamLevelMajor, majorGames[i], majorTeam)) {
            mGames[mGameCount].mGame = majorGames[i];
            mGames[mGameCount].mLevel = kTeamLevelMajor;
            if (database->IsGamePlayed(majorGames[i], kTeamLevelMajor))
                mGames[mGameCount].mState = cGameChoice::OVER;
            else
                mGames[mGameCount].mState = cGameChoice::OPEN;
            mGameCount++;
        }
    }
    if (calendar->HasAllStarGame(day, kTeamLevelMajor) == 1) {
        int game = calendar->FindAllStarGame(kTeamLevelMajor);
        mGames[mGameCount].mGame = game;
        mGames[mGameCount].mLevel = kTeamLevelMajor;
        if (database->IsGamePlayed(game, kTeamLevelMajor) == 1)
            mGames[mGameCount].mState = cGameChoice::OVER;
        else
            mGames[mGameCount].mState = cGameChoice::OPEN;
        mGameCount++;
    }
    cFEScreenData* data = &cFESettings::Get()->mData;
    data->mGamesToPlay = CountGamesToPlay();
    if (mGameCount > 1) {
        bool hasSwapped;
        do {
            hasSwapped = false;
            for (i = 0; i < mGameCount - 1; i++) {
                int time = gDatabase->GetGameTime(mGames[i].mGame, mGames[i].mLevel);
                int nextTime = gDatabase->GetGameTime(mGames[i + 1].mGame, mGames[i + 1].mLevel);
                if (time > nextTime) {
                    int game = mGames[i + 1].mGame;
                    int level = mGames[i + 1].mLevel;
                    int state = mGames[i + 1].mState;
                    mGames[i + 1].mGame = mGames[i].mGame;
                    mGames[i + 1].mLevel = mGames[i].mLevel;
                    mGames[i + 1].mState = mGames[i].mState;
                    mGames[i].mGame = game;
                    mGames[i].mLevel = level;
                    mGames[i].mState = state;
                    hasSwapped = true;
                }
            }
        } while (hasSwapped);
    }
}

// How many games are left to play.
int cFEFPlayOrSimMulti::CountGamesToPlay() {
    int count = 0;
    for (int i = 0; i < mGameCount; i++) {
        if (mGames[i].mState == cGameChoice::OPEN)
            count++;
    }
    return count;
}

// Forgets the games of the day.
void cFEFPlayOrSimMulti::ClearGames() {
    for (int i = 0; i < MAX_GAMES; i++) {
        mGames[i].mGame = -1;
        mGames[i].mLevel = -1;
        mGames[i].mState = cGameChoice::NONE;
    }
    mGameCount = 0;
}

// Shows the games of the day. Three fit on the screen, so with no more the scroll bar goes.
void cFEFPlayOrSimMulti::ShowGames() {
    ListGames();
    mGameGrid->SetSelection(0, 0);
    mGameGrid->SetRowCount(mGameCount, false);
    mGameGrid->SetHighlighted(true);
    for (int i = 0; i < mGameCount; i++) {
        if (mGames[i].mGame != -1)
            ShowGame(mGameGrid->GetCell(i, 0)->AsGroup(), mGames[i].mGame, mGames[i].mLevel);
    }
    if (mGameCount <= 3)
        mGameGrid->Get("VSCROLL", true)->AsGroup()->SetVisible(false);
}

// Shows a game: both teams, when it starts and the logo of its league.
void cFEFPlayOrSimMulti::ShowGame(cFEGroup* cell, int game, int level) {
    unsigned short text[12];
    ShowTeam(cell->Get("AWAY", true)->AsGroup(), TEAM_AWAY, game, level);
    ShowTeam(cell->Get("HOME", true)->AsGroup(), TEAM_HOME, game, level);
    HoursAndMinutes time = MinutesToHoursAndMinutes(gDatabase->GetGameTime(game, level));
    FormatTime(&time, text);
    cell->Get("TIME", true)->AsText()->SetText(text);
    cell->Get("LEAGUELOGO", true)->AsShapeList()->SetIndex(level);
}

// Shows a team's name and logo in its half of a game.
void cFEFPlayOrSimMulti::ShowTeam(cFEGroup* group, int side, int game, int level) {
    char name[32];
    unsigned int key = gDatabase->GetGameTeam(game, side, level);
    gDatabase->ReadLookupTextByKey(TEAMTEXT_ABBREVIATION, key, name);
    group->Get("TEAM", true)->AsTextList()->SetText(name);
    group->Get("LARGELOGOS", true)->AsShapeList()->SelectTeam(key, false);
}

// What Update does next.
void cFEFPlayOrSimMulti::SetState(int state) {
    mState = state;
}

// Left moves between play and simulate for the selected game.
bool cFEFPlayOrSimMulti::OnLeft(int pad) {
    mGameGrid->GetSelectedCell()->AsGroup()->Get("CELL", true)->AsGridGroup()->OnLeft();
    return true;
}

// Left was let go.
bool cFEFPlayOrSimMulti::OnLeftReleased(int pad) {
    mGameGrid->GetSelectedCell()->AsGroup()->Get("CELL", true)->AsGridGroup()->OnLeftReleased();
    return true;
}

// Right moves between play and simulate for the selected game.
bool cFEFPlayOrSimMulti::OnRight(int pad) {
    mGameGrid->GetSelectedCell()->AsGroup()->Get("CELL", true)->AsGridGroup()->OnRight();
    return true;
}

// Right was let go.
bool cFEFPlayOrSimMulti::OnRightReleased(int pad) {
    mGameGrid->GetSelectedCell()->AsGroup()->Get("CELL", true)->AsGridGroup()->OnRightReleased();
    return true;
}

// Remembers which game is selected.
void cFEFPlayOrSimMulti::OnBeginFrame() {
    mPointed = mGameGrid->GetRow();
}

// The pointer plays the selected game when it is over that game's buttons.
bool cFEFPlayOrSimMulti::OnPointer(cFEElement* element, int cell, int row, int column) {
    int game = mGameGrid->GetRow();
    if (element != mGameGrid->GetSelectedCell()->AsGroup()->Get("CELL", true)->AsGridGroup()) {
        ShowStates();
        return false;
    }
    if (mGames[game].mState == cGameChoice::OPEN && mPointed == game) {
        OnNavBar(COMMAND_PICK, 0);
        ShowStates();
    }
    return true;
}

// Shows for each game what can be done with it: the choice only for the selected game that is still
// to be played, the score for one that is over, and a line of text for one with nothing left to do.
void cFEFPlayOrSimMulti::ShowStates() {
    for (int i = 0; i < mGameCount; i++) {
        if (mGames[i].mState == cGameChoice::OPEN) {
            mGameGrid->GetCell(i, 0)->AsGroup()->Get("CELL", true)->AsGridGroup()->SetVisible(false);
            mGameGrid->GetCell(i, 0)->AsGroup()->Get("CELL", true)->AsGridGroup()->SetEnabled(false);
        } else if (mGames[i].mState == cGameChoice::GONE) {
            mGameGrid->GetCell(i, 0)->AsGroup()->Get("CELL", true)->AsGridGroup()->SetVisible(false);
            mGameGrid->GetCell(i, 0)->AsGroup()->Get("CELL", true)->AsGridGroup()->SetEnabled(false);
            mGameGrid->GetCell(i, 0)->AsGroup()->GetPath("GAME/WINLOSS")->AsTextList()->SetVisible(true);
            mGameGrid->GetCell(i, 0)->AsGroup()->GetPath("GAME/WINLOSS")->AsTextList()->SetTextId(20293);
        } else if (mGames[i].mState == cGameChoice::OVER) {
            mGameGrid->GetCell(i, 0)->AsGroup()->Get("CELL", true)->AsGridGroup()->SetVisible(true);
            mGameGrid->GetCell(i, 0)->AsGroup()->Get("CELL", true)->AsGridGroup()->SetEnabled(false);
            mGameGrid->GetCell(i, 0)->AsGroup()->GetPath("CELL/X0Y0/SCORE")->AsText()->SetVisible(true);
            mGameGrid->GetCell(i, 0)->AsGroup()->GetPath("CELL/X1Y0/SCORE")->AsText()->SetVisible(true);
        }
    }
    if (mGames[mGameGrid->GetRow()].mState == cGameChoice::OPEN) {
        mGameGrid->GetSelectedCell()->AsGroup()->Get("CELL", true)->AsGridGroup()->SetVisible(true);
        mGameGrid->GetSelectedCell()->AsGroup()->Get("CELL", true)->AsGridGroup()->SetEnabled(true);
        mGameGrid->GetSelectedCell()->AsGroup()->GetPath("CELL")->AsGridGroup()->SetSelection(0, 0);
    } else {
        mGameGrid->GetSelectedCell()->AsGroup()->GetPath("CELL/X0Y0")->AsGroup()->SetEnabled(false);
        mGameGrid->GetSelectedCell()->AsGroup()->GetPath("CELL/X1Y0")->AsGroup()->SetEnabled(false);
        if (mGames[mGameGrid->GetRow()].mState == cGameChoice::OVER) {
            mGameGrid->GetSelectedCell()->AsGroup()->GetPath("CELL/X0Y0/SCORE")->AsText()->SetVisible(true);
            mGameGrid->GetSelectedCell()->AsGroup()->GetPath("CELL/X1Y0/SCORE")->AsText()->SetVisible(true);
        } else {
            mGameGrid->GetSelectedCell()->AsGroup()->GetPath("GAME/WINLOSS")->AsTextList()->SetVisible(true);
            mGameGrid->GetSelectedCell()->AsGroup()->GetPath("GAME/WINLOSS")->AsTextList()->SetTextId(20293);
        }
    }
    UpdateNavBar();
}

// Moves up in the list of games and lights the choice of the game there.
bool cFEFPlayOrSimMulti::OnUp(int pad) {
    if (mGameGrid->GetRow() > 0) {
        mGameGrid->OnUp();
        ShowStates();
    }
    return true;
}

// Up was let go: the list of games stops scrolling.
bool cFEFPlayOrSimMulti::OnUpReleased(int pad) {
    if (mGameGrid->GetRow() > 0) {
        mGameGrid->OnUpReleased();
        ShowStates();
    }
    return true;
}

// Moves down in the list of games and lights the choice of the game there.
bool cFEFPlayOrSimMulti::OnDown(int pad) {
    if (mGameGrid->GetRow() < mGameCount - 1) {
        mGameGrid->OnDown();
        ShowStates();
    }
    return true;
}

// Down was let go: the list of games stops scrolling.
bool cFEFPlayOrSimMulti::OnDownReleased(int pad) {
    if (mGameGrid->GetRow() < mGameCount - 1) {
        mGameGrid->OnDownReleased();
        ShowStates();
    }
    return true;
}
