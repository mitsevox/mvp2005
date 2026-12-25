#include "common/frontend/screens/fefmgrdecision.h"

#include "common/audio/audio.h"
#include "common/calendar.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/leagues.h"
#include "common/database/ownerfinances.h"
#include "common/database/playoffs.h"
#include "common/database/rosters.h"
#include "common/database/season.h"
#include "common/database/standings.h"
#include "common/database/teamrecords.h"
#include "common/frontend/fecardaccess.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fescreenanim.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/fefrightbar.h"
#include "common/frontend/screens/feftopbar.h"
#include "common/frontend/screens/fesimprogress.h"
#include "realcore/realstd/ustr.h"

#include <string.h>

// Set when the menus are left to run by themselves: questions are answered without the user.
extern bool lbl_8061A48C;
// Whether the letter beside the e-mail command is on: it flies in when it goes off.
extern bool sIsEmailIconShown;

// The parts are found when the screen comes up. The screens after this one begin with today.
cFEFMgrDecision::cFEFMgrDecision(const char* name, bool visible, bool enabled, int x, int y,
                                 int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mFranchiseGrid = 0;
    mPopup = 0;
    mSimulation = 0;
    mNextStep = STEP_SIMULATE_DAY;
    mHasGame = 0;
    strcpy(mNextScreen, "");
    cFESettings::Get()->mData.SetDayToCurrent();
}

// Settles whose turn it is when nobody has been chosen yet.
void cFEFMgrDecision::Init() {
    cFEMenuScreen::Init();
    if (!cFESettings::Get()->mData.GetUnk644())
        cFESettings::Get()->mData.SetUnk644ToCurrent();
}

// Lights up the menu of the mode that is played, and names its first command after what comes
// next: a game, a day without one, the playoffs, the off-season or the end of the career.
void cFEFMgrDecision::OnEnter() {
    cFEMenuScreen::OnEnter();
    cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
    unsigned int organization = lbl_8061930C->GetLabelRowWord(0);
    mTeamToFix = 0;
    if (cFESettings::Get()->mData.GetUnk644() < cFESettings::Get()->mData.GetDay()) {
        if (FindAnim("DATECHANGE"))
            FindAnim("DATECHANGE")->Start();
        if (FindAnim("ENTER"))
            FindAnim("ENTER")->mPlaying = false;
    }

    if (cFESettings::Get()->IsDynasty()) {
        mFranchiseGroup = Get("FRANCHISEGROUP", true)->AsGroup();
        mFranchiseGrid = Get("FRANCHISEGRID", true)->AsGridGroup();
        Get("OWNERGROUP", true)->AsGroup()->SetEnabled(false);
        Get("OWNERGROUP", true)->AsGroup()->SetVisible(false);
        Get("FRANCHISEGROUP", true)->AsGroup()->SetEnabled(true);
        Get("FRANCHISEGROUP", true)->AsGroup()->SetVisible(true);
        mFranchiseGrid->SetEnabled(true);
        mFranchiseGrid->SetVisible(true);
        cFEText* title =
            cFEManager::Get()->GetScreen("TITLESLIDE")->GetType(FEELEMENT_TEXT, true)->AsText();
        cFEShape* plate =
            cFEManager::Get()->GetScreen("TITLESLIDE")->GetType(FEELEMENT_SHAPE, true)->AsShape();
        title->SetText(lbl_8061977C->GetText(6070));
        PlaceTitle(title, plate);
    } else if (cFESettings::Get()->IsOwner()) {
        mFranchiseGroup = Get("OWNERGROUP", true)->AsGroup();
        mFranchiseGrid = Get("OWNERGRID", true)->AsGridGroup();
        Get("FRANCHISEGROUP", true)->AsGroup()->SetEnabled(false);
        Get("FRANCHISEGROUP", true)->AsGroup()->SetVisible(false);
        Get("OWNERGROUP", true)->AsGroup()->SetEnabled(true);
        Get("OWNERGROUP", true)->AsGroup()->SetVisible(true);
        mFranchiseGrid->SetEnabled(true);
        mFranchiseGrid->SetVisible(true);
        cFEText* title =
            cFEManager::Get()->GetScreen("TITLESLIDE")->GetType(FEELEMENT_TEXT, true)->AsText();
        cFEShape* plate =
            cFEManager::Get()->GetScreen("TITLESLIDE")->GetType(FEELEMENT_SHAPE, true)->AsShape();
        title->SetText(lbl_8061977C->GetText(22335));
        PlaceTitle(title, plate);
    }

    if (cFESettings::Get()->IsOwner() == true &&
        cSeason::Get()->mCalendar->IsFirstDay(cSeason::Get()->mDay) &&
        cSeason::Get()->IsRegularSeason() == true)
        lbl_8061930C->GetOwnerFinances()->UpdateNews();

    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->Add(1, 627);
    navBar->AddAccept();
    AddProfileButton(navBar, 0);
    FindPopups();
    mHasGame = calendar->IsNextGameDay(cSeason::Get()->GetCurrentDay(), organization);
    UpdateMenu();
    cFEGroup* play = mFranchiseGrid->GetCell(0, 0)->AsGroup();
    cFEGroup* info;
    if (cFESettings::Get()->IsDynasty())
        info = mFranchiseGrid->GetCell(5, 0)->AsGroup();
    else
        info = mFranchiseGrid->GetCell(6, 0)->AsGroup();

    int race = RACE_OPEN;
    int round = GetPlayoffRound(cFESettings::Get()->mData.mUnk600);
    if ((round >= PLAYOFF_ROUND_DIVISION && round <= PLAYOFF_ROUND_FINAL) ||
        cSeason::Get()->IsRegularSeasonOver() == true) {
        race = RACE_ELIMINATED;
        for (DatabaseTeamLevel level = kTeamLevelMajor; level < kTeamLevelCount; ++level) {
            int status = GetPlayoffStatus(organization, level);
            if (status == RACE_CLINCHED && GetPlayoffRound(level) > PLAYOFF_ROUND_LEAGUE)
                status = RACE_ELIMINATED;
            if (status == RACE_OPEN)
                race = RACE_OPEN;
            else if (status == RACE_CLINCHED && race != RACE_OPEN)
                race = RACE_CLINCHED;
        }
    }

    OnDayChanged();
    cFESettings::Get()->mData.SetUnk644ToCurrent();
    PackedCalendarDate date = GetDayDate(cSeason::Get()->GetCurrentDay());
    int lastYear = 2005;
    if (cFESettings::Get()->IsDynasty() == true)
        lastYear = 2125;
    else if (cFESettings::Get()->IsOwner() == true)
        lastYear = 2035;

    if (date.year >= lastYear) {
        mNextStep = STEP_END_CAREER;
        play->Get("PLAY", true)->AsTextButton()->SetTextId(6407);
        play->Get("TX1", true)->AsText()->SetTextId(6407);
        mFranchiseGrid->SetCellEnabled(4, 0, false);
    } else if (cSeason::Get()->ArePlayoffsOver() == true) {
        mNextStep = STEP_START_OFFSEASON;
        if (lbl_8061930C->GetGameMode() == GAMEMODE_SEASON ||
            GetDayDate(cSeason::Get()->GetCurrentDay()).year > 2124) {
            mFranchiseGrid->SetCellEnabled(0, 0, false);
            mFranchiseGrid->SetRow(1);
        } else {
            play->Get("PLAY", true)->AsTextButton()->SetTextId(9076);
            play->Get("TX1", true)->AsText()->SetTextId(9076);
        }
        mFranchiseGrid->Get("SCOUTINGREPORT", true)->AsTextButton()->SetTextId(14425);
        info->Get("INFOMENU", true)->AsTextButton()->SetTextId(17501);
    } else if (cSeason::Get()->IsRegularSeasonOver() == true) {
        if (race == RACE_CLINCHED) {
            mNextStep = STEP_START_PLAYOFFS;
            play->Get("PLAY", true)->AsTextButton()->SetTextId(9077);
            play->Get("TX1", true)->AsText()->SetTextId(9077);
        } else {
            mNextStep = STEP_SIMULATE_PLAYOFFS;
            play->Get("PLAY", true)->AsTextButton()->SetTextId(9078);
            play->Get("TX1", true)->AsText()->SetTextId(9078);
        }
        if (cFESettings::Get()->IsOwner())
            mFranchiseGrid->GetCell(3, 0)
                ->AsGroup()
                ->GetType(FEELEMENT_TEXT_BUTTON, true)
                ->AsTextButton()
                ->SetTextId(14426);
        else
            mFranchiseGrid->GetCell(2, 0)
                ->AsGroup()
                ->GetType(FEELEMENT_TEXT_BUTTON, true)
                ->AsTextButton()
                ->SetTextId(14426);
        info->Get("INFOMENU", true)->AsTextButton()->SetTextId(17500);
    } else if (cSeason::Get()->IsSpringTrainingOver() == true) {
        mNextStep = STEP_END_SPRING_TRAINING;
        play->Get("PLAY", true)->AsTextButton()->SetTextId(9079);
        play->Get("TX1", true)->AsText()->SetTextId(9079);
    } else if (round > PLAYOFF_ROUND_NONE && race == RACE_ELIMINATED) {
        mNextStep = STEP_SIMULATE_REST_OF_PLAYOFFS;
        play->Get("PLAY", true)->AsTextButton()->SetTextId(9078);
        play->Get("TX1", true)->AsText()->SetTextId(9078);
    } else if (mHasGame == true) {
        mNextStep = STEP_PLAY_GAME;
        play->Get("PLAY", true)->AsTextButton()->SetTextId(9070);
        play->Get("TX1", true)->AsText()->SetTextId(9070);
    } else if (calendar->HasAllStarGame(cSeason::Get()->GetCurrentDay(), kTeamLevelMajor) == true) {
        mNextStep = STEP_PLAY_GAME;
        play->Get("PLAY", true)->AsTextButton()->SetTextId(9069);
        play->Get("TX1", true)->AsText()->SetTextId(9069);
    } else {
        mNextStep = STEP_SIMULATE_DAY;
        play->Get("PLAY", true)->AsTextButton()->SetTextId(9075);
        play->Get("TX1", true)->AsText()->SetTextId(9075);
    }
    if (round >= PLAYOFF_ROUND_DIVISION && round <= PLAYOFF_ROUND_FINAL)
        info->Get("INFOMENU", true)->AsTextButton()->SetTextId(14423);

    Unk8046D9E8();
    if (cSeason::Get()->IsPlayoffs() && !cFESettings::Get()->mData.mWasPlayoffsStartShown) {
        bool isStart = true;
        for (int level = 0; level < kTeamLevelCount; ++level) {
            if (lbl_8061930C->GetNextGame(level)) {
                isStart = false;
                break;
            }
        }
        if (isStart) {
            TellWhoIsInPlayoffs();
            cFESettings::Get()->mData.mWasPlayoffsStartShown = true;
        }
    }
    if (cSeason::Get()->IsSpringTraining()) {
        cFEText* title =
            cFEManager::Get()->GetScreen("TITLESLIDE")->GetType(FEELEMENT_TEXT, true)->AsText();
        cFEShape* plate =
            cFEManager::Get()->GetScreen("TITLESLIDE")->GetType(FEELEMENT_SHAPE, true)->AsShape();
        title->SetText(lbl_8061977C->GetText(17101));
        PlaceTitle(title, plate);
        ((cFEFRightBar*)cFEManager::Get()->FindScreen("FRIGHTBAR"))->SetUnk144(0);
        cFEFTopBar* topBar = (cFEFTopBar*)cFEManager::Get()->GetScreen("FTOPBAR");
        cFESettings::Get()->mData.SetUnk600(0);
        topBar->ShowTeam();
        topBar->SetVisible(false);
    }
}

// The bar at the right is left. EA has this function here and not with the rest of its class.
void cFEFRightBar::OnExit() {
    ((cFEFRightBar*)cFEManager::Get()->FindScreen("FRIGHTBAR"))->SetUnk144(1);
}

// Has the simulation deal with what the day that is on begins with. Its popup stays hidden.
void cFEFMgrDecision::Unk8046D9E8() {
    mSimulation->Unk80470710(0);
}

// Writes today's date and the date of the day that was shown before.
void cFEFMgrDecision::UpdateDates() {
    unsigned short text[32];
    cFEText* date = mFranchiseGroup->Get("DATE", true)->AsText();
    cFEText* previousDate = mFranchiseGroup->Get("PREVDATE", true)->AsText();
    PackedCalendarDate today = GetDayDate(cSeason::Get()->GetCurrentDay());
    PackedCalendarDate previous = GetDayDate(cFESettings::Get()->mData.GetUnk644());
    FormatDate(&today, text, FEDATE_WEEKDAY);
    date->SetText(text);
    FormatDate(&previous, text, FEDATE_WEEKDAY);
    previousDate->SetText(text);
}

// Writes the dates of the new day.
void cFEFMgrDecision::OnDayChanged() {
    UpdateDates();
}

// Has nothing of its own to do each frame.
void cFEFMgrDecision::Update() {
    cFEMenuScreen::Update();
}

// Moves down in the menu.
bool cFEFMgrDecision::OnDown(int pad) {
    mFranchiseGrid->OnDown();
    return true;
}

// Down was let go: the menu stops scrolling.
bool cFEFMgrDecision::OnDownReleased(int pad) {
    mFranchiseGrid->OnDownReleased();
    return true;
}

// Moves up in the menu.
bool cFEFMgrDecision::OnUp(int pad) {
    mFranchiseGrid->OnUp();
    return true;
}

// Up was let go: the menu stops scrolling.
bool cFEFMgrDecision::OnUpReleased(int pad) {
    mFranchiseGrid->OnUpReleased();
    return true;
}

// Asks before the franchise is left.
bool cFEFMgrDecision::OnBack(int pad) {
    AskToQuit();
    return true;
}

// Runs the selected command. Before anything is played, the rosters have to be in order; the first
// command then takes the season to its next step.
void cFEFMgrDecision::RunCommand() {
    if (!strcmp(mFranchiseGrid->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName,
                "QUIT")) {
        AskToQuit();
        return;
    }
    if (!strcmp(mFranchiseGrid->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName,
                "PLAY") ||
        !strcmp(mFranchiseGrid->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName,
                "SCHEDULE") ||
        (cSeason::Get()->IsSpringTraining() &&
         !strcmp(mFranchiseGrid->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName,
                 "TEAMGOALS"))) {
        unsigned int team = 0;
        int problem = 0;
        if (!cSeason::Get()->CheckUserRosters(&team, &problem)) {
            AskFixRoster(team, problem);
            return;
        }
        if (lbl_8061930C->GetPayloadHighFlag(lbl_8061930C->GetLabelRowWord(0)) &&
            !cSeason::Get()->IsSpringTraining()) {
            AskRosters();
            return;
        }
    }
    if (mFranchiseGrid->GetRow() == 0) {
        int nextStep = mNextStep;
        if (cFESettings::Get()->mGoesToOffseason)
            mNextStep = STEP_START_OFFSEASON;
        FrontendAudio::Get()->Play(157);
        SetUnk130(1);
        switch (mNextStep) {
        case STEP_PLAY_GAME:
            SetNextScreen("PLAY");
            SimulateToGame();
            break;
        case STEP_SIMULATE_DAY:
            SetNextScreen("ENDDAY");
            SimulateDay();
            break;
        case STEP_START_OFFSEASON:
            AskToStartOffseason();
            break;
        case STEP_START_PLAYOFFS:
            StartPlayoffs();
            break;
        case STEP_SIMULATE_PLAYOFFS:
        case STEP_SIMULATE_REST_OF_PLAYOFFS:
            AskSimulatePlayoffs();
            break;
        case STEP_END_SPRING_TRAINING:
            AskToEndSpringTraining();
            break;
        case STEP_END_CAREER:
            if (cFESettings::Get()->IsOwner())
                SetNextScreen("RETIRE");
            else
                SetNextScreen("GAMEOVER");
            cFEManager::Get()->GoToNextScreen(this);
            break;
        }
        mNextStep = nextStep;
    } else {
        cFEManager::Get()->GoToNextScreen(this);
    }
}

// Says what is wrong with the roster of a club and asks whether the computer is to put it right.
void cFEFMgrDecision::AskFixRoster(unsigned int team, int problem) {
    unsigned short text[1000];
    FormatRosterProblem(team, problem, text);
    AppendText(text, lbl_8061977C->GetText(17617));
    mTeamToFix = team;
    mPopup->SetOpenSound(1);
    mPopup->Set(this, OnFixRosterAnswer, 0, text, 2, -1, 1, lbl_8061977C->GetText(1001),
                lbl_8061977C->GetText(1000), 0, 0, 0, 0);
    mPopup->Open();
}

// Asks whether the clubs may go over their budget, since a roster cannot be put in order within it.
// Both answers go on with the day.
void cFEFMgrDecision::AskToLiftBudget() {
    mPopup->SetOpenSound(0);
    mPopup->Set(this, OnBudgetAnswer, 0, 19790, 2, -1, 1, 1000, 1001, 0, 0, 0, 0);
    mPopup->Open();
}

// Asks what to do about the rosters before the day begins: leave them to the user, or have the
// computer set them.
void cFEFMgrDecision::AskRosters() {
    mPopup->SetOpenSound(0);
    mPopup->Set(this, OnRostersAnswer, 0, 23752, 3, -1, 1, 1000, 1001, 19878, 0, 0, 0);
    mPopup->Open();
}

// Yes: puts the roster right. When another club of the user is not in order yet, the computer puts
// all the rosters in order and the day begins; if it can't, the user is asked to lift the budget.
void cFEFMgrDecision::OnFixRosterAnswer(int choice, cFEMenuScreen* owner) {
    cSeason* season = cSeason::Get();
    cFEFMgrDecision* screen = (cFEFMgrDecision*)owner;
    switch (choice) {
    case 0:
        break;
    case 1:
        FixLineups(screen->mTeamToFix);
        unsigned int team = 0;
        int problem = 0;
        if (!season->CheckUserRosters(&team, &problem)) {
            if (!season->CheckRosters()) {
                screen->AskToLiftBudget();
            } else {
                screen->SetUnk130(1);
                screen->Unk8046D9E8();
            }
        }
        break;
    }
}

// Yes: the clubs no longer have to keep to a budget.
void cFEFMgrDecision::OnBudgetAnswer(int choice, cFEMenuScreen* owner) {
    if (choice == 0)
        lbl_8061930C->GetSavedGameOptions()->mUsesBudget = false;
    ((cFEFMgrDecision*)owner)->Unk8046D9E8();
}

// Goes on without asking again: for yes, for no, or for the third answer, which has the computer
// set the rosters first.
void cFEFMgrDecision::OnRostersAnswer(int choice, cFEMenuScreen* owner) {
    cFEFMgrDecision* screen = (cFEFMgrDecision*)owner;
    switch (choice) {
    case 0:
        lbl_8061930C->SetPayloadHighFlag(lbl_8061930C->GetLabelRowWord(0), false);
        screen->SetUnk130(1);
        break;
    case 1:
        lbl_8061930C->SetPayloadHighFlag(lbl_8061930C->GetLabelRowWord(0), false);
        break;
    case 2:
        lbl_8061930C->SetPayloadHighFlag(lbl_8061930C->GetLabelRowWord(0), false);
        FixRosters(lbl_8061930C->GetLabelRowWord(0));
        screen->SetUnk130(1);
        break;
    }
    screen->Unk8046D9E8();
}

// Remembers who pressed the button, and runs the selected command.
bool cFEFMgrDecision::OnAccept(int pad) {
    cFESettings::Get()->mData.mController = pad;
    RunCommand();
    return true;
}

// Turns off the commands that today has no use for, names the one that changes in spring training,
// and shows the letter beside the e-mail when some of it is new.
void cFEFMgrDecision::UpdateMenu() {
    cSeason* season = cSeason::Get();
    int row;
    if (cFESettings::Get()->IsDynasty())
        row = 2;
    else if (cFESettings::Get()->IsOwner())
        row = 3;
    else
        row = 0;
    if (!mHasGame) {
        if (season->mCalendar->HasAllStarGame(season->GetCurrentDay(), kTeamLevelMajor)) {
            mFranchiseGrid->SetCellEnabled(3, 0, false);
            return;
        }
        if (!season->ArePlayoffsOver() && !season->IsRegularSeasonOver())
            mFranchiseGrid->SetCellEnabled(row, 0, false);
    }
    if (season->IsSpringTraining()) {
        bool isDone = true;
        mFranchiseGrid->SetRowEnabled(row, false);
        mFranchiseGrid->Get("TEAMGOALS", true)->AsTextButton()->SetTextId(271);
        if (CountMiniGames(MINIGAME_BATTING) < MAX_MINI_GAMES
            || CountMiniGames(MINIGAME_PITCHING) < MAX_MINI_GAMES)
            isDone = false;
        mFranchiseGrid->SetRowEnabled(7, !isDone);
    } else if (cFESettings::Get()->IsOwner()) {
        mFranchiseGrid->Get("TEAMGOALS", true)->AsTextButton()->SetTextId(19874);
    } else if (cFESettings::Get()->IsDynasty()) {
        mFranchiseGrid->Get("TEAMGOALS", true)->AsTextButton()->SetTextId(6880);
    }

    int count = lbl_8061930C->CountCompactRows();
    bool hasEmail = false;
    int latestDay = 0;
    for (int i = 0; i < count; ++i) {
        if (!lbl_8061930C->GetCompactRow(i)->mFlags.mExpires) {
            hasEmail = true;
            if (lbl_8061930C->GetCompactRow(i)->GetDay() > latestDay)
                latestDay = lbl_8061930C->GetCompactRow(i)->GetDay();
        }
    }
    cFESettings::Get()->mData.SetUnk064(0, latestDay);
    cFEElement* icon = mFranchiseGrid->GetCell(1, 0)->Find("EMAILICON", true);
    if (icon) {
        cFEShape* shape = icon->AsShape();
        if (cFESettings::Get()->mData.mUnk064 == 0 && hasEmail) {
            sIsEmailIconShown = true;
        } else {
            if (sIsEmailIconShown) {
                cFEElement* away = Find("EMAILAWAY", true);
                if (away)
                    away->SetVisible(true);
            }
            sIsEmailIconShown = false;
        }
        shape->SetVisible(sIsEmailIconShown);
    }
}

// Goes on to the screen that was picked, or else to the one that the selected command is named
// after. Some commands lead elsewhere at certain times of the year or in owner mode.
void cFEFMgrDecision::GetNextScreen(char* name) {
    bool isPicked = strcmp(mNextScreen, "") != 0;
    if (!isPicked) {
        SetNextScreen(
            mFranchiseGrid->GetSelectedCell()->GetType(FEELEMENT_TEXT_BUTTON, true)->mName);
        if (!strcmp(mNextScreen, "SCOUTINGREPORT")) {
            int round = GetPlayoffRound(cFESettings::Get()->mData.mUnk600);
            if (round == PLAYOFF_ROUND_OVER)
                SetNextScreen("PLAYOFFAWARDS");
            else if (round == PLAYOFF_ROUND_NONE &&
                     lbl_8061930C->IsScheduleOver(kTeamLevelMajor) == true)
                SetNextScreen("SEASONAWARDS");
        }
        if (!strcmp(mNextScreen, "TEAMGOALS")) {
            if (cSeason::Get()->IsSpringTraining())
                SetNextScreen("MINIGAMES");
            else if (cFESettings::Get()->IsOwner())
                SetNextScreen("ORGINFO");
        }
    }
    if (!strcmp(mNextScreen, "SAVE")) {
        if (cFESettings::Get()->IsDynasty()) {
            const unsigned short* fileName = lbl_8061977C->GetText(1552);
            cFESettings::Get()->mData.SetSave(cFECardAccess::ACTION_SAVE, DYNASTY_SECTIONS,
                                              fileName);
        } else {
            const unsigned short* fileName = lbl_8061977C->GetText(1566);
            cFESettings::Get()->mData.SetSave(cFECardAccess::ACTION_SAVE, OWNER_SECTIONS, fileName);
        }
    }
    strncpy(name, mNextScreen, 15);
    name[15] = 0;
}

// The pointer runs the command it is on, if that is on offer.
bool cFEFMgrDecision::OnPointer(cFEElement* element, int cell, int row, int column) {
    if (element != mFranchiseGrid)
        return false;
    if (mFranchiseGrid->GetCell(row, column)->mEnabled) {
        RunCommand();
        return true;
    }
    return false;
}

// Asks whether to leave the season, in the words of the mode that is played.
void cFEFMgrDecision::AskToQuit() {
    int textId = 8;
    if (cFESettings::Get()->IsDynasty()) {
        textId = 20410;
    } else if (cFESettings::Get()->IsOwner()) {
        textId = 22336;
    }
    mPopup->SetOpenSound(1);
    mPopup->Set(this, OnQuitAnswer, MayNotLeave, textId, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    mPopup->Open();
}

// Yes: ends the season and leaves.
void cFEFMgrDecision::OnQuitAnswer(int choice, cFEMenuScreen* owner) {
    if (lbl_8061A48C)
        choice = 1;
    switch (choice) {
    case 0:
        break;
    case 1:
        cSeason::Get()->End(1);
        owner->SetUnk130(1);
        cFEScreenName name;
        name = "QUIT";
        cFEManager::Get()->GoToScreen(name.mText, owner);
        break;
    }
}

// Yes: goes on to the off-season, or out of spring training.
void cFEFMgrDecision::OnEndStageAnswer(int choice, cFEMenuScreen* owner) {
    if (lbl_8061A48C)
        choice = 1;
    switch (choice) {
    case 0:
        break;
    case 1:
        if (cSeason::Get()->IsPlayoffs())
            ((cFEFMgrDecision*)owner)->StartOffseason();
        else
            ((cFEFMgrDecision*)owner)->ShowPlayerProgress();
        break;
    }
}

// Asks whether to simulate the playoffs.
void cFEFMgrDecision::AskSimulatePlayoffs() {
    mPopup->SetOpenSound(1);
    mPopup->Set(this, OnSimulatePlayoffsAnswer, 0, 14610, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    mPopup->Open();
}

// Asks, once the playoffs are over, whether to go on to the off-season.
void cFEFMgrDecision::AskToStartOffseason() {
    mPopup->SetOpenSound(1);
    mPopup->Set(this, OnEndStageAnswer, 0, 14802, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    mPopup->Open();
}

// Asks whether to go on once spring training is over.
void cFEFMgrDecision::AskToEndSpringTraining() {
    mPopup->SetOpenSound(1);
    mPopup->Set(this, OnEndStageAnswer, 0, 14791, 2, -1, 1, 1001, 1000, 0, 0, 0, 0);
    mPopup->Open();
}

// Yes: simulates the playoffs.
void cFEFMgrDecision::OnSimulatePlayoffsAnswer(int choice, cFEMenuScreen* owner) {
    if (lbl_8061A48C)
        choice = 1;
    switch (choice) {
    case 0:
        break;
    case 1:
        ((cFEFMgrDecision*)owner)->SimulatePlayoffs();
        break;
    }
}

// Simulates the playoffs and shows how they ended.
void cFEFMgrDecision::SimulatePlayoffs() {
    SetNextScreen("PLAYOFFEND");
    mSimulation->PlayToYearEnd(0, 1, -1);
}

// Has the days up to the next game of the user simulated.
void cFEFMgrDecision::SimulateToGame() {
    mSimulation->PlaySchedule(0, 1, 2, -1);
}

// Has the day that is on show simulated.
void cFEFMgrDecision::SimulateDay() {
    mSimulation->PlayNextGame(0, 1, 1, -1);
}

// Goes on to the off-season of the mode that is played.
void cFEFMgrDecision::StartOffseason() {
    if (cFESettings::Get()->IsDynasty())
        SetNextScreen("OFFSEASON");
    else
        SetNextScreen("OM_OFFSEASON");
    SetUnk130(1);
    mSimulation->PlayOffseason();
}

// Goes on to the playoffs.
void cFEFMgrDecision::StartPlayoffs() {
    SetNextScreen("BEGINPLAYOFFS");
    SetUnk130(1);
    mSimulation->PlayRegularSeason();
}

// Simulates what is left and shows how the players have come on.
void cFEFMgrDecision::ShowPlayerProgress() {
    SetNextScreen("PLAYERPROGRESS");
    SetUnk130(1);
    mSimulation->FixOtherRosters();
}

// Finds the popup that plays the days and the one that asks.
void cFEFMgrDecision::FindPopups() {
    mSimulation = (cFESimProgress*)cFEManager::Get()->FindScreen("SIMPROGRESS");
    mSimulation->SetEndCallback(OnSimulationDone);
    mPopup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    mPopup->SetOpenSound(0);
}

// The simulation is over: goes on to the next screen unless it was started with the value 0. When a
// dynasty has just played the last day of its regular season, the next screen is that for its end.
void cFEFMgrDecision::OnSimulationDone(int cancelled, int value) {
    cFEFMgrDecision* screen = (cFEFMgrDecision*)cFEManager::Get()->GetScreen("FMGRDECISION");
    if (value) {
        if (cFESettings::Get()->IsDynasty()) {
            cFEScreenName name;
            screen->GetNextScreen(name.mText);
            if (!strcmp(name.mText, "ENDDAY") && cSeason::Get()->IsRegularSeasonOver())
                screen->SetNextScreen("SEASONEND");
        }
        cFEManager::Get()->GoToNextScreen(screen);
    }
}

// Picks the screen to go on to; 0 keeps the one picked before.
void cFEFMgrDecision::SetNextScreen(const char* name) {
    if (name)
        strncpy(mNextScreen, name, sizeof(mNextScreen));
}

// The selection in the menu is lit only while the screen has the controller.
void cFEFMgrDecision::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    mFranchiseGrid->SetHighlighted(enabled);
}

// The first command opens the profiles.
void cFEFMgrDecision::OnNavBar(int command, int pad) {
    if (command == 0) {
        cFEScreenName name;
        name = "PROFILES";
        cFEManager::Get()->GoToScreen(name.mText, this);
    }
}

// Offers the user profile on the navigation bar.
void cFEFMgrDecision::Unk290() {
    AddProfileButton((cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR"), 0);
}

// Tells at the start of the playoffs how each of the user's four clubs stands: not in them, in the
// first round, or waiting for an opponent.
void cFEFMgrDecision::TellWhoIsInPlayoffs() {
    int textIds[kTeamLevelCount];
    unsigned int teams[kTeamLevelCount];
    DatabaseLocaleResources* locale = lbl_8061977C;
    unsigned int organization = lbl_8061930C->GetLabelRowWord(0);
    int i;
    for (i = 0; i < kTeamLevelCount; ++i) {
        textIds[i] = 0;
        teams[i] = GetAffiliate(organization, i);
    }
    cPlayoffSeries series[kMaxPlayoffSeries];
    for (int level = 0; level < kTeamLevelCount; ++level) {
        textIds[level] = 17973;
        int count = ListPlayoffSeries(GetPlayoffRound(level), series, kMaxPlayoffSeries, level);
        for (i = 0; i < count; ++i) {
            if (series[i].GetHomeTeam() == series[i].GetAwayTeam() &&
                series[i].GetAwayTeam() == teams[level])
                textIds[level] = 24000;
            else if (series[i].GetHomeTeam() == teams[level] ||
                     series[i].GetAwayTeam() == teams[level])
                textIds[level] = 24001;
        }
    }
    unsigned short text[400];
    const unsigned short* format = locale->GetText(14576);
    const unsigned short* major = locale->GetText(textIds[kTeamLevelMajor]);
    const unsigned short* tripleA = locale->GetText(textIds[kTeamLevelAAA]);
    const unsigned short* doubleA = locale->GetText(textIds[kTeamLevelAA]);
    USTR_sprintf(text, format, major, tripleA, doubleA, locale->GetText(textIds[kTeamLevelA]));
    mPopup->Set(this, OnPlayoffsMessageClosed, 0, text, 1, -1, 1, lbl_8061977C->GetText(9950), 0, 0,
                0, 1, 0);
    mPopup->Open();
}
