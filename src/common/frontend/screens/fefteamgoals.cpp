#include "common/frontend/screens/fefteamgoals.h"

#include "common/audio/audio.h"
#include "common/clamp.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaseemailkinds.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/leagues.h"
#include "common/database/happiness.h"
#include "common/database/playoffs.h"
#include "common/database/rosters.h"
#include "common/database/season.h"
#include "common/database/teamgoals.h"
#include "common/database/teamrecords.h"
#include "common/frontend/fecareer.h"
#include "common/frontend/fechoices.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/femeter.h"
#include "common/frontend/femovieplayer.h"
#include "common/frontend/fepopup.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/screens/fefticker.h"
#include "common/frontend/screens/feftopbar.h"
#include "common/frontend/screens/feplayoffs.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>
#include <string.h>

// Starts with nothing looked up or chosen.
cFEFTeamGoals::cFEFTeamGoals(const char* name, bool visible, bool enabled, int x, int y, int width,
                             int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mFirstPage = 0;
}

// Finds the bars on the left: one for each level, with the team's name, its pictures and, for the
// major league, its rivals.
void cFEFTeamGoals::Init() {
    cFEMenuScreen::Init();
    mPage = PAGE_NONE;
    mLevel = kTeamLevelMajor;
    HideBars();
    mBar = Get("LEFTBARMLB", true)->AsGroup();
    Get("SG1", true)->AsSpinGroup()->Get("TEAM", true)->AsTextList()->SetExtraTeams(false);
    mLevels[kTeamLevelMajor].mBar = Get("LEFTBARMLB", true)->AsGroup();
    mLevels[kTeamLevelAAA].mBar = Get("LEFTBARAAA", true)->AsGroup();
    mLevels[kTeamLevelAA].mBar = Get("LEFTBARAA", true)->AsGroup();
    mLevels[kTeamLevelA].mBar = Get("LEFTBARA", true)->AsGroup();
    for (DatabaseTeamLevel level = kTeamLevelMajor; level < kTeamLevelCount; ++level) {
        LevelBar& bar = mLevels[level];
        bar.mTeamName = bar.mBar->Get("TEAMNAME", true)->AsTextList();
        bar.mTeamName->SetExtraTeams(false);
        bar.mTeamName->SetLeague(level, false);
        bar.mTeamLogo = bar.mBar->Get("TEAMLOGO", true)->AsShapeList();
        bar.mTeamLogo->SetExtraTeams(false);
        bar.mTeamLogo->SetLeague(level, false);
        if (level == kTeamLevelMajor) {
            bar.mRivals[0] = bar.mBar->Get("RIVAL0", true)->AsShapeList();
            bar.mRivals[0]->SetLeague(level, false);
            bar.mRivals[1] = bar.mBar->Get("RIVAL1", true)->AsShapeList();
            bar.mRivals[1]->SetLeague(level, false);
            bar.mRivals[2] = bar.mBar->Get("RIVAL2", true)->AsShapeList();
            bar.mRivals[2]->SetLeague(level, false);
        }
        bar.mTeamColour = bar.mBar->Get("TEAMCOLOUR", true)->AsShapeList();
        bar.mTeamColour->SetExtraTeams(false);
        bar.mTeamColour->SetLeague(level, false);
        bar.mGradient = bar.mBar->Get("TOP", true)->AsGroup()->Get("GRADIENT", true)->AsShapeList();
        bar.mGradient->SetExtraTeams(false);
        bar.mGradient->SetLeague(level, false);
        bar.mBar->SetVisible(false);
        bar.mLevel = level;
    }
}

// Ranks the teams of every level and opens the page that the settings ask for.
void cFEFTeamGoals::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFESettings* settings = cFESettings::Get();
    mCanChangeTeam = false;
    ((cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR"))->Attach(this);
    int stamp = settings->mStamp;
    mRatings[kTeamLevelMajor].Load(kTeamLevelMajor);
    mRatings[kTeamLevelAAA].Load(kTeamLevelAAA);
    mRatings[kTeamLevelAA].Load(kTeamLevelAA);
    mRatings[kTeamLevelA].Load(kTeamLevelA);
    switch (stamp) {
    case FE_STAMP_TEAMGOALSMODE_TEAM_SELECT:
        mCanGoBack = false;
        mCanAccept = true;
        mCanChangeTeam = true;
        ShowPage(PAGE_ORGANIZATION);
        break;
    case FE_STAMP_TEAMGOALSMODE_TEAM_GOALS:
        mCanAccept = false;
        mCanGoBack = true;
        ShowPage(PAGE_CHOICE);
        break;
    case FE_STAMP_TEAMGOALSMODE_ORGANIZATION_INFO:
        mCanAccept = false;
        mCanChangeTeam = false;
        mCanGoBack = true;
        ShowPage(PAGE_ORGANIZATION);
        break;
    case FE_STAMP_TEAMGOALSMODE_MANAGEMENT_OFFER:
        ShowPage(PAGE_NEW_SEASON);
        break;
    case FE_STAMP_TEAMGOALSMODE_MONTHLY_SUMMARY:
        ShowPage(PAGE_MONTH);
        break;
    case FE_STAMP_TEAMGOALSMODE_END_OF_REGULAR_SEASON:
        ShowPage(PAGE_SEASON_END);
        break;
    case FE_STAMP_TEAMGOALSMODE_SEASON_SUMMARY:
        ShowPage(PAGE_PLAYOFFS_END);
        break;
    }
}

// Leaves the page that is shown and shows another one.
void cFEFTeamGoals::ShowPage(int page) {
    if (!mFirstPage)
        mFirstPage = page;
    switch (mPage) {
    case PAGE_NONE:
        break;
    case PAGE_ORGANIZATION:
        HideLevels();
        break;
    case PAGE_NEW_SEASON:
        break;
    case PAGE_CHOICE:
        HideLeftBar();
        break;
    }
    switch (page) {
    case PAGE_ORGANIZATION:
        ShowOrganization();
        break;
    case PAGE_NEW_SEASON:
        ShowForNewSeason();
        break;
    case PAGE_MONTH:
        ShowForMonth();
        break;
    case PAGE_SEASON_END:
        ShowForSeasonEnd();
        break;
    case PAGE_PLAYOFFS_END:
        ShowForPlayoffsEnd();
        break;
    case PAGE_CHOICE:
        ShowForChoice();
        break;
    case PAGE_JOB:
        ShowForNewJob();
        break;
    }
    if (mFirstPage == PAGE_ORGANIZATION)
        mCanGoBack = true;
    mPage = page;
    ShowParts();
}

// Shows the parts of the screen that the page uses, and the buttons on the navigation bar.
void cFEFTeamGoals::ShowParts() {
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    if (mHasButtons)
        navBar->Add(0, 16);
    else if (mCanAccept)
        navBar->AddAccept();
    if (mCanGoBack)
        navBar->AddBack();
    Get("BUTTONS", true)->SetVisible(mHasButtons);
    cFEFTopBar* topBar = (cFEFTopBar*)cFEManager::Get()->GetScreen("FTOPBAR")->AsScreen();
    topBar->SetVisible(!mHidesTopBar);
    topBar->SetTeam(cFESettings::GetTeamKey(mTeam));
    cFEFTicker* ticker = (cFEFTicker*)cFEManager::Get()->GetScreen("FTICKER");
    ticker->SetVisible(!mHidesTicker);
    if (mHidesTicker)
        ticker->SetStopped(1);
    Get("FRANCHISEGOALS", true)->SetVisible(!mHidesGoals);
    Get("GOALART", true)->SetVisible(!mHidesGoals);
    cFESpinGroup* spin = Get("SG1", true)->AsSpinGroup();
    spin->Get("TEAM", true)->AsTextList()->SetLeague(GetTeamLeague(mTeam), false);
    spin->Get("TEAM", true)->AsTextList()->SelectTeamByKey(cFESettings::GetTeamKey(mTeam));
    spin->SetArrowsVisible(mCanChangeTeam);
    if (lbl_8061930C->GetSavedGameOptions()->mUsesBudget != 1) {
        Get("BUDGETSTUFF", true)->SetVisible(false);
        Get("BUDGETBACKING", true)->SetVisible(false);
    }
    cOnDemandManager::Get()->SetFileLimit(9);
    if (mHidesGoals)
        cFEMoviePlayer::Get()->Pause(1, 1);
    ShowTeam();
}

// Offers the button that goes on, unless the screen was opened from the main menu of a franchise in
// play.
void cFEFTeamGoals::ShowNextButton(const unsigned short* text) {
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    if (!cFESettings::Get()->mData.mFantasyDraftMode)
        navBar->Add(2, text, 0);
    else
        navBar->Remove(2);
}

// The page with the four teams of an organization. It starts with the user's own.
void cFEFTeamGoals::ShowOrganization() {
    mHidesTopBar = true;
    mHidesTicker = true;
    mHidesGoals = true;
    mUnk148 = 1;
    mHasButtons = false;
    mOffersJobs = 0;
    mAsksAboutJob = 0;
    mCanBeFired = 0;
    mShowsMonth = 0;
    mChangesBudget = 0;
    HideBars();
    if (mPage == PAGE_NONE) {
        unsigned int organization;
        unsigned int team;
        if (cFESettings::Get()->mStamp == FE_STAMP_TEAMGOALSMODE_ORGANIZATION_INFO) {
            organization = lbl_8061930C->GetLabelRowWord(0);
            team = lbl_8061930C->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
        } else {
            unsigned int key = cFESettings::GetUserTeamKey();
            organization = lbl_8061930C->GetOrganization(key);
            team = lbl_8061930C->ReadPayloadIntByKey(ORG_TEAM_MLB, organization);
        }
        mTeam = cFESettings::FindTeam(team);
    }
    for (DatabaseTeamLevel level = kTeamLevelMajor; level < kTeamLevelCount; ++level) {
        LevelBar& bar = mLevels[level];
        bar.mTeamLogo = bar.mBar->Get("TEAMLOGO", true)->AsShapeList();
        bar.mTeamColour = bar.mBar->Get("TEAMCOLOUR", true)->AsShapeList();
        bar.mGradient = bar.mBar->Get("TOP", true)->AsGroup()->Get("GRADIENT", true)->AsShapeList();
        bar.mBar->SetVisible(true);
    }
    if (!cFESettings::Get()->IsOwner())
        ShowNextButton(lbl_8061977C->GetText(6880));
    else if (cFESettings::Get()->mStamp == FE_STAMP_TEAMGOALSMODE_ORGANIZATION_INFO)
        ShowNextButton(lbl_8061977C->GetText(23314));
    ShowTitle(PAGE_ORGANIZATION);
}

// Hides the bars of the four levels.
void cFEFTeamGoals::HideLevels() {
    for (DatabaseTeamLevel level = kTeamLevelMajor; level < kTeamLevelCount; ++level)
        mLevels[level].mBar->SetVisible(false);
}

// The goals of the team the user is about to take, which starts as the user's own one.
void cFEFTeamGoals::ShowForChoice() {
    mHidesTopBar = true;
    mHidesGoals = false;
    mHasButtons = false;
    mOffersJobs = 0;
    mAsksAboutJob = 0;
    mCanBeFired = 0;
    mShowsMonth = 0;
    mHidesTicker = true;
    mChangesBudget = 0;
    if (mPage == PAGE_NONE)
        mTeam = cFESettings::FindTeam(lbl_8061930C->GetLabelRowWord(0));
    unsigned int key = cFESettings::GetTeamKey(mTeam);
    HideBars();
    mBar = Get("LEFTBAR", true)->AsGroup();
    mBar->SetVisible(true);
    mTeamLogo = mBar->Get("TEAMLOGO", true)->AsShapeList();
    mTeamLogo->SelectTeam(key, false);
    mTeamColour = mBar->Get("TEAMCOLOUR", true)->AsShapeList();
    mTeamColour->SelectTeam(key, false);
    mGradient = mBar->Get("TOP", true)->AsGroup()->Get("GRADIENT", true)->AsShapeList();
    mGradient->SelectTeam(key, false);
    ShowNextButton(lbl_8061977C->GetText(10652));
    ShowTitle(PAGE_CHOICE);
}

// Hides the bar on the left.
void cFEFTeamGoals::HideLeftBar() {
    mBar->SetVisible(false);
}

// Tells the user whether the job goes on and asks for an answer. A manager who has done well or who
// was fired is asked whether to take the team; the others can only go on.
void cFEFTeamGoals::AskAboutJob() {
    unsigned short text[500];
    char name[100];
    unsigned short teamName[100];
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    bool isWanted = GetManagerRating() > 7 || cFESettings::Get()->mData.mIsFired;
    lbl_8061930C->WritePayloadValueByKey(ORG_COMPLETEKEYGOALS, lbl_8061930C->GetLabelRowWord(0), 0);
    lbl_8061930C->ReadLookupTextByKey(TEAMTEXT_NAME, cFESettings::Get()->mData.mOfferedTeam, name);
    USTR_decodehex(teamName, (const unsigned char*)name);
    if (!isWanted && !cFESettings::Get()->mData.mIsFired) {
        USTR_substitute(text, lbl_8061977C->GetText(6904), teamName);
    } else {
        int organization = mOrganization;
        if (lbl_8061930C->GetOrganization(cFESettings::Get()->mData.mOfferedTeam) == organization)
            USTR_substitute(text, lbl_8061977C->GetText(20023), teamName);
        else
            USTR_substitute(text, lbl_8061977C->GetText(6902), teamName);
    }
    popup->SetOpenSound(0);
    popup->Set(this, OnJobAnswer, MayNotLeave, text, isWanted ? 3 : 1, -1, 1,
               lbl_8061977C->GetText(13703), lbl_8061977C->GetText(13704),
               lbl_8061977C->GetText(9104), 0, 0, false);
    popup->Open();
}

// The goals for the season that starts. The buttons stay dark until the message over them
// is closed.
void cFEFTeamGoals::ShowForNewSeason() {
    mHidesTopBar = false;
    mHidesTicker = true;
    mHidesGoals = false;
    mHasButtons = false;
    mCanGoBack = false;
    mCanAccept = true;
    mOffersJobs = 0;
    mCanBeFired = 0;
    mShowsMonth = 0;
    mChangesBudget = 0;
    mAsksAboutJob = 1;
    mTeam = cFESettings::FindTeam(cFESettings::Get()->mData.mOfferedTeam);
    HideBars();
    mBar = Get("SEASONBAR", true)->AsGroup();
    mBar->SetVisible(true);
    mTeamLogo = mBar->Get("TEAMLOGO", true)->AsShapeList();
    mTeamLogo->SelectTeam(cFESettings::GetTeamKey(mTeam), false);
    mOrganization = lbl_8061930C->GetLabelRowWord(0);
    AskAboutJob();
    SetEnabled(false);
    Get("BUTTONS", true)->SetHighlighted(false);
    ShowTitle(PAGE_NEW_SEASON);
    cSeason::Get()->SetUserOrganization(cFESettings::GetTeamKey(mTeam));
}

// How the goals stand at the end of a month.
void cFEFTeamGoals::ShowForMonth() {
    mHidesTopBar = false;
    mHidesTicker = true;
    mHidesGoals = false;
    mHasButtons = false;
    mCanGoBack = false;
    mCanAccept = true;
    mCanChangeTeam = false;
    mOffersJobs = 0;
    mAsksAboutJob = 0;
    mCanBeFired = 0;
    mChangesBudget = 0;
    mShowsMonth = 1;
    mTeam = cFESettings::FindTeam(lbl_8061930C->GetLabelRowWord(0));
    HideBars();
    mBar = Get("MONTHLYBAR", true)->AsGroup();
    mBar->SetVisible(true);
    mTeamLogo = mBar->Get("TEAMLOGO", true)->AsShapeList();
    mTeamLogo->SelectTeam(cFESettings::GetTeamKey(mTeam), false);
    ShowTitle(PAGE_MONTH);
}

// How the regular season went. The goals that depend on its end are settled first.
void cFEFTeamGoals::ShowForSeasonEnd() {
    mHidesTopBar = false;
    mHidesTicker = true;
    mHidesGoals = false;
    mHasButtons = false;
    mCanGoBack = false;
    mCanAccept = true;
    mCanChangeTeam = false;
    mOffersJobs = 0;
    mAsksAboutJob = 0;
    mCanBeFired = 0;
    mShowsMonth = 1;
    mChangesBudget = 0;
    mTeam = cFESettings::FindTeam(lbl_8061930C->GetLabelRowWord(0));
    if (cSeason::Get()->IsRegularSeason()) {
        cTeamGoals goals(lbl_8061930C->GetLabelRowWord(0), lbl_8061930C);
        goals.OnRegularSeasonOver();
    }
    HideBars();
    mBar = Get("MONTHLYBAR", true)->AsGroup();
    mBar->SetVisible(true);
    mTeamLogo = mBar->Get("TEAMLOGO", true)->AsShapeList();
    mTeamLogo->SelectTeam(cFESettings::GetTeamKey(mTeam), false);
    ShowTitle(PAGE_SEASON_END);
}

// How the whole season went. The goals of the playoffs are settled first.
void cFEFTeamGoals::ShowForPlayoffsEnd() {
    mHidesTopBar = false;
    mHidesTicker = true;
    mHidesGoals = false;
    mHasButtons = false;
    mCanGoBack = false;
    mCanAccept = true;
    mCanChangeTeam = false;
    mOffersJobs = 1;
    mAsksAboutJob = 0;
    mCanBeFired = 1;
    mChangesBudget = 1;
    mShowsMonth = 0;
    mTeam = cFESettings::FindTeam(
        lbl_8061930C->ReadPayloadIntByKey(ORG_TEAM_MLB, lbl_8061930C->GetLabelRowWord(0)));
    cFESettings::Get()->mData.SetUnk600(GetTeamLeague(mTeam));
    if (!cFESettings::Get()->mGoesToOffseason) {
        cTeamGoals goals(lbl_8061930C->GetLabelRowWord(0), lbl_8061930C);
        goals.OnPlayoffsOver();
    }
    HideBars();
    mBar = Get("SEASONBAR", true)->AsGroup();
    mBar->SetVisible(true);
    mTeamLogo = mBar->Get("TEAMLOGO", true)->AsShapeList();
    mTeamLogo->SelectTeam(cFESettings::GetTeamKey(mTeam), false);
    ShowTitle(PAGE_PLAYOFFS_END);
}

// The page for a job: the bar of the first team and the two buttons. The goals are hidden.
void cFEFTeamGoals::ShowForNewJob() {
    mHidesTopBar = false;
    mHidesTicker = true;
    mHidesGoals = true;
    mHasButtons = true;
    mCanGoBack = true;
    mCanAccept = false;
    mOffersJobs = 0;
    mCanBeFired = 0;
    mShowsMonth = 0;
    mChangesBudget = 0;
    mTeam = 0;
    mAsksAboutJob = 1;
    HideBars();
    mBar = Get("LEFTBARMLB", true)->AsGroup();
    mBar->SetVisible(true);
    mTeamLogo = mBar->Get("TEAMLOGO", true)->AsShapeList();
    mTeamLogo->SelectTeam(cFESettings::GetTeamKey(mTeam), false);
    ShowTitle(PAGE_JOB);
}

// Writes the title of a page.
void cFEFTeamGoals::ShowTitle(int page) {
    const unsigned short* text = 0;
    DatabaseLocaleResources* locale = lbl_8061977C;
    switch (page) {
    case PAGE_ORGANIZATION:
        if (mFirstPage == PAGE_ORGANIZATION &&
            cFESettings::Get()->mStamp != FE_STAMP_TEAMGOALSMODE_ORGANIZATION_INFO)
            text = locale->GetText(10651);
        else
            text = locale->GetText(19874);
        break;
    case PAGE_NEW_SEASON:
        text = locale->GetText(6890);
        break;
    case PAGE_MONTH:
        text = locale->GetText(9500);
        break;
    case PAGE_SEASON_END:
        text = locale->GetText(14422);
        break;
    case PAGE_PLAYOFFS_END:
        text = locale->GetText(8070);
        break;
    case PAGE_CHOICE:
        text = locale->GetText(6880);
        break;
    case PAGE_JOB:
        text = locale->GetText(10653);
        break;
    }
    cFEGroup* slide = Get("TITLESLIDE", true)->AsGroup();
    slide->Get("TITLESLIDE", true)->AsText()->SetText(text);
    slide->Get("TITLESLIDE1", true)->AsText()->SetText(text);
    PlaceTitle(slide->Get("TITLESLIDE1", true)->AsText(),
               slide->Get("UNDERSCORE", true)->AsShape());
}

// The user takes the team that was chosen. The first time the welcome letters and the goals of the
// owner arrive by email.
void cFEFTeamGoals::OnExited() {
    if (mCanChangeTeam) {
        unsigned int key = cFESettings::GetTeamKey(mTeam);
        int organization = lbl_8061930C->GetOrganization(key);
        cSeason::Get()->SetUserOrganization(organization);
        if (!lbl_8061930C->ReadPayloadValueByKey(ORG_NUMYEARSIN, organization)) {
            int strength = lbl_8061930C->ReadLookupIntByKey(TEAM_STRENGTH_TIER, key);
            lbl_8061930C->GetEmailInbox()->SendWelcome(1);
            if (lbl_8061930C->GetSavedGameOptions()->mUseRatingBoost == 1)
                lbl_8061930C->GetEmailInbox()->SendWelcome(0);
            lbl_8061930C->GetEmailInbox()->SendGoals(key, strength);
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

// Goes back, when the page allows it. While a team is chosen a box has the user wait first.
bool cFEFTeamGoals::OnBack(int pad) {
    if (mCanGoBack == true) {
        if (cFESettings::Get()->mStamp == FE_STAMP_TEAMGOALSMODE_TEAM_SELECT) {
            cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
            popup->SetWait(this, 0, OnBackWaitDone, OnWaitOver, 14945, -1, 0.5f, 1);
            popup->Open();
        } else {
            cFEScreenName name;
            if (cFESettings::Get()->IsOwner() == true &&
                cFESettings::Get()->mStamp == FE_STAMP_TEAMGOALSMODE_TEAM_SELECT)
                name = "OWNER_BACK";
            else
                name = "BACK";
            cFEManager::Get()->GoToScreen(name.mText, this);
        }
    }
    return true;
}

// Goes on from the page: at the end of a season the owner tells the new budget first, and a job has
// to be answered. A new franchise goes on to the draft or to the season.
bool cFEFTeamGoals::OnAccept(int pad) {
    if (mCanAccept || mHasButtons) {
        MarkEntered();
        if (mChangesBudget) {
            int steps = ChangeUserBudget();
            cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
            if (lbl_8061930C->GetSavedGameOptions()->mUsesBudget == 1) {
                if (steps) {
                    unsigned short text[100];
                    unsigned short money[20];
                    FormatMoney(money, lbl_8061930C->GetMoney(Max(steps, -steps)), 0, 3);
                    USTR_substitute2(text, lbl_8061977C->GetText(14161),
                                     steps >= 0 ? lbl_8061977C->GetText(14162)
                                                : lbl_8061977C->GetText(14163),
                                     money);
                    popup->Set(this, OnGoalsAccepted, MayNotLeave, text, 1, -1, 1,
                               lbl_8061977C->GetText(9950), 0, 0, 0, 0, false);
                } else {
                    popup->Set(this, OnGoalsAccepted, MayNotLeave, 14807, 1, -1, 1, 9950, 0, 0, 0,
                               0, false);
                }
                popup->Open();
            } else {
                OnGoalsAccepted(0, this);
            }
        } else if (mAsksAboutJob) {
            AskAboutJob();
        } else {
            cFEScreenName name;
            if (cFESettings::Get()->mData.mFantasyDraftMode ||
                cFESettings::Get()->mData.mStaffDraftMode)
                name = "FANTASYDRAFT";
            else if (cFESettings::Get()->IsOwner() && mFirstPage == PAGE_ORGANIZATION)
                name = "OWNER_ADVANCE";
            else if (cFESettings::Get()->IsFranchise())
                name = "ADVANCE";
            mUnk148 = 0;
            cFEManager::Get()->GoToScreen(name.mText, this);
        }
    }
    return true;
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
    if (mHasButtons)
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
    if (mHasButtons)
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
    if (mHasButtons)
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
    if (mHasButtons)
        Get("BUTTONS", true)->AsGridGroup()->OnDownReleased();
    return false;
}

// The number of an organization's team at the given level.
int cFEFTeamGoals::FindTeamAtLevel(int level, int organization) {
    int field = GetLevelTeamField(level);
    return cFESettings::FindTeam(lbl_8061930C->ReadPayloadIntByKey(field, organization));
}

// Finds the four teams of a team's organization and shows their names and pictures in the bars.
void cFEFTeamGoals::ShowLevelTeams(unsigned int team) {
    unsigned int organization = lbl_8061930C->GetOrganization(team);
    for (DatabaseTeamLevel level = kTeamLevelMajor; level < kTeamLevelCount; ++level) {
        LevelBar& bar = mLevels[level];
        bar.mTeam = FindTeamAtLevel(bar.mLevel, organization);
        unsigned int key = cFESettings::GetTeamKey(bar.mTeam);
        bar.mTeamName->SelectTeam(key, false);
        bar.mTeamLogo->SelectTeam(key, false);
        bar.mTeamColour->SelectTeam(key, false);
        bar.mGradient->SelectTeam(key, false);
    }
}

// Gives the three pictures of the screen the colours of a team.
void cFEFTeamGoals::SelectTeamShapes(int team) {
    mTeamLogo->SelectTeam(team, false);
    mTeamColour->SelectTeam(team, false);
    mGradient->SelectTeam(team, false);
}

// Shows the chosen team: its pictures and what the page tells about it.
void cFEFTeamGoals::ShowTeam() {
    unsigned int key = cFESettings::GetTeamKey(mTeam);
    ShowLevelTeams(key);
    if (mShowsMonth)
        ShowMonth();
    unsigned int organization = lbl_8061930C->GetOrganization(key);
    int team = FindTeamAtLevel(mLevel, organization);
    switch (mPage) {
    case PAGE_ORGANIZATION:
        ShowRivals();
        ShowLevelRatings();
        break;
    case PAGE_CHOICE:
        ShowMoney();
        ShowGoals();
        SelectTeamShapes(cFESettings::GetTeamKey(team));
        ShowYear();
        break;
    case PAGE_MONTH:
    case PAGE_SEASON_END:
        mTeamLogo->SelectTeam(cFESettings::GetTeamKey(team), false);
        ShowGoals();
        ShowYear();
        break;
    case PAGE_PLAYOFFS_END:
        mTeamLogo->SelectTeam(cFESettings::GetTeamKey(team), false);
        ShowPlayoffs();
        ShowGoals();
        ShowYear();
        break;
    case PAGE_JOB: {
        mTeamLogo->SelectTeam(cFESettings::GetTeamKey(team), false);
        int level = lbl_8061930C->GetTeamLevel(key);
        cFESettings::Get()->mData.SetUnk600(level);
        break;
    }
    case PAGE_NEW_SEASON:
        mTeamLogo->SelectTeam(cFESettings::GetTeamKey(team), false);
        ShowPlayoffs();
        ShowGoals();
        ShowYear();
        break;
    }
}

// Shows how good each of the four teams is, or nothing before a fantasy draft.
void cFEFTeamGoals::ShowLevelRatings() {
    DatabaseTeamRatings* ratings[kTeamLevelCount] = {
        &mRatings[kTeamLevelMajor], &mRatings[kTeamLevelAAA], &mRatings[kTeamLevelAA],
        &mRatings[kTeamLevelA]};
    for (DatabaseTeamLevel level = kTeamLevelMajor; level < kTeamLevelCount; ++level) {
        LevelBar& bar = mLevels[level];
        cFEGroup* group = bar.mBar->Get("RATINGS", true)->AsGroup();
        unsigned int key = cFESettings::GetTeamKey(bar.mTeam);
        if (!cFESettings::Get()->mData.mFantasyDraftMode)
            ShowTeamRatings(group, ratings[level], key, 1);
        else
            ShowNoTeamRatings(group);
    }
}

// Shows the money of the team's organization: what is left, the budget and the payroll. Without a
// budget only the payroll is known.
void cFEFTeamGoals::ShowMoney() {
    unsigned short text[52];
    cDatabaseTableManager* tables = lbl_8061930C;
    int hasBudget = 0;
    if (tables->GetSavedGameOptions()->mUsesBudget == 1)
        hasBudget = 1;
    unsigned int organization = tables->GetOrganization(cFESettings::GetTeamKey(mTeam));
    float money;
    if (hasBudget) {
        money = tables->GetMoneyLeft(organization);
        FormatMoney(text, money, 0, 3);
        mBar->GetPath("TEAMGOALS/BANK")->AsText()->SetText(text);
    } else {
        mBar->GetPath("TEAMGOALS/BANK")->AsText()->SetTextId(6731);
    }
    if (hasBudget) {
        money = tables->GetBudget(organization);
        FormatMoney(text, money, 0, 3);
        mBar->GetPath("TEAMGOALS/BUDGET")->AsText()->SetText(text);
    } else {
        mBar->GetPath("TEAMGOALS/BUDGET")->AsText()->SetTextId(6731);
    }
    money = tables->GetPayroll(organization);
    FormatMoney(text, money, 0, 3);
    mBar->GetPath("TEAMGOALS/PAYROLL")->AsText()->SetText(text);
}

// Lists the owner's eight goals. In a running season each has a check mark once it is reached, or
// how far it has come.
void cFEFTeamGoals::ShowGoals() {
    unsigned short text[400];
    unsigned short progress[20];
    unsigned int organization = lbl_8061930C->GetOrganization(cFESettings::GetTeamKey(mTeam));
    bool showProgress = true;
    if (cFESettings::Get()->mStamp == FE_STAMP_TEAMGOALSMODE_TEAM_SELECT ||
        cFESettings::Get()->mStamp == FE_STAMP_TEAMGOALSMODE_MANAGEMENT_OFFER)
        showProgress = false;
    cFEGridGroup* grid = Get("CELL", true)->AsGridGroup();
    cTeamGoals goals(organization, lbl_8061930C);
    for (int i = 0; i < cTeamGoals::kNumGoals; ++i) {
        goals.GetText(i, text);
        grid->SetCellText(i, 1, text, FEELEMENT_TEXT);
        if (showProgress) {
            if (goals.IsReached(i)) {
                grid->SetCellValue(i, 0, 0, FEELEMENT_SHAPE_LIST);
                grid->GetCell(i, 0)->Get("CHECKBOX", true)->SetVisible(true);
                grid->GetCell(i, 2)->SetVisible(false);
            } else {
                goals.GetProgressText(i, progress);
                grid->SetCellText(i, 2, progress, FEELEMENT_TEXT);
                grid->GetCell(i, 0)->Get("CHECKBOX", true)->SetVisible(false);
            }
        } else {
            grid->SetCellValue(i, 0, 1, FEELEMENT_SHAPE_LIST);
            grid->GetCell(i, 0)->Get("CHECKBOX", true)->SetVisible(false);
            grid->GetCell(i, 2)->SetVisible(false);
        }
    }
}

// Shows the logos of the major league team's three rivals.
void cFEFTeamGoals::ShowRivals() {
    cTeamRivals* rivals = lbl_8061930C->GetTeamRivals();
    LevelBar& bar = mLevels[kTeamLevelMajor];
    for (int i = 0; i < FE_NUM_ELEMENTS(bar.mRivals); ++i) {
        unsigned int rival = rivals->GetRivalAt(mTeam, i);
        bar.mRivals[i]->SelectTeam(rival, false);
    }
}

// Where the screen leads to at the end of a season: a manager can be fired, and one who stays is
// asked by the same club again in the last of each three seasons.
void cFEFTeamGoals::GetNextScreen(char* name) {
    name[0] = '\0';
    const char* next;
    if (mCanBeFired) {
        int isFired = IsManagerFired();
        cFESettings::Get()->mData.mIsFired = isFired;
    }
    if (mCanBeFired && cFESettings::Get()->mData.mIsFired) {
        cFESettings::Get()->mData.mIsFired = 1;
        next = "FIRED";
    } else if (mOffersJobs) {
        int team = 0;
        if (GetJobOffer(&team)) {
            cFESettings::Get()->mData.mOfferedTeam = team;
            next = "JOBOFFER";
        } else {
            next = "NOJOBOFFER";
        }
    } else {
        next = "";
    }
    strcpy(name, next);
}

// The pointer pressed one of the two buttons: goes on.
bool cFEFTeamGoals::Unk248(cFEElement* element) {
    const char* name = element->mName;
    if (mHasButtons && element->mType == FEELEMENT_TEXT_BUTTON &&
        (strcmp(name, "ACCEPT") == 0 || strcmp(name, "DECLINE") == 0)) {
        cFEManager::Get()->GoToNextScreen(this);
        return true;
    }
    return false;
}

// The goals were turned down: the user may choose a team again.
void cFEFTeamGoals::StartChoice() {
    mCanGoBack = false;
    mCanAccept = true;
    mCanChangeTeam = true;
    ShowPage(PAGE_ORGANIZATION);
}

// Hides all the bars.
void cFEFTeamGoals::HideBars() {
    Get("LEFTBAR", true)->SetVisible(false);
    Get("LEFTBARMLB", true)->SetVisible(false);
    Get("SEASONBAR", true)->SetVisible(false);
    Get("MONTHLYBAR", true)->SetVisible(false);
}

// The answer to the question about the job. Taking it makes the team the user's own, or starts new
// goals when it is the user's team already. Whoever was fired has to confirm a refusal; the others
// go on to choose a team.
void cFEFTeamGoals::OnJobAnswer(int choice, cFEMenuScreen* owner) {
    cFEFTeamGoals* screen = (cFEFTeamGoals*)owner;
    screen->SetEnabled(true);
    cFEScreenName name;
    switch (choice) {
    case 0: {
        cFESettings* settings = cFESettings::Get();
        unsigned int organization = lbl_8061930C->GetOrganization(settings->mData.mOfferedTeam);
        if (screen->mOrganization != organization) {
            cSeason::Get()->SetUserOrganization(organization);
        } else {
            cTeamGoals goals(lbl_8061930C->GetLabelRowWord(0), lbl_8061930C);
            goals.Reset(0);
        }
        name = "HAVEJOB";
        screen->SetUnk130(1);
        cFEManager::Get()->GoToScreen(name.mText, screen);
        break;
    }
    case 1:
        if (cFESettings::Get()->mData.mIsFired) {
            cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
            popup->Set(screen, OnRefuseAnswer, MayNotLeave, 6903, 2, -1, 1, 9950, 9951, 0, 0, 0,
                       false);
            popup->Open();
            screen->SetEnabled(false);
        } else {
            screen->StartChoice();
        }
        break;
    case 2:
        break;
    }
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
        screen->AskAboutJob();
        break;
    }
    screen->SetEnabled(false);
}

// Shows how the month went, or at the end the season: the year, how the players get along, the games
// won and lost, and the team's place by strength.
void cFEFTeamGoals::ShowMonth() {
    char text[400];
    unsigned int key = cFESettings::GetTeamKey(mTeam);
    PackedCalendarDate date = GetDayDate(cSeason::Get()->GetCurrentDay());
    int month = date.month - 2;
    cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
    cFEGroup* bar = mBar;
    ShowStandings();
    sprintf(text, "%d", date.year);
    bar->GetPath("MEDIUM/YEAR")->AsText()->SetText(text);
    float strength = cSeason::Get()->GetTeamStrength(key);
    SetMeterValue(bar->Get("CHEMISTRY", true)->AsGroup(), strength);
    int wins;
    int losses;
    if (cFESettings::Get()->mStamp != FE_STAMP_TEAMGOALSMODE_END_OF_REGULAR_SEASON) {
        calendar->GetMonthRecord(key, month, &wins, &losses);
    } else {
        wins = (int)lbl_8061930C->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, key, 1);
        losses = (int)lbl_8061930C->ReadLookupPairFloatByKey(TEAM_RECORD_LOSSES, key, 1);
    }
    sprintf(text, "%d-%d", wins, losses);
    bar->Get("WLVAL", true)->AsText()->SetText(text);
    DatabaseTeamRatings* ratings[kTeamLevelCount] = {
        &mRatings[kTeamLevelMajor], &mRatings[kTeamLevelAAA], &mRatings[kTeamLevelAA],
        &mRatings[kTeamLevelA]};
    int rank = ratings[lbl_8061930C->GetTeamLevel(key)]->GetOverallRank(key);
    bar->Get("RATING", true)->AsText()->SetText(GetOrdinalText(rank));
}

// Shows what the club thinks of the manager, the team's strength, and how it did in each round of
// the playoffs.
void cFEFTeamGoals::ShowPlayoffs() {
    unsigned int key = cFESettings::GetTeamKey(mTeam);
    int level = lbl_8061930C->GetTeamLevel(key);
    int rating = GetManagerRatingText();
    mBar->GetPath("MEDIUM/RATING/RATING")->AsText()->SetTextId(rating);
    float strength = cSeason::Get()->GetTeamStrength(key);
    SetMeterValue(mBar->Get("CHEMISTRY", true)->AsGroup(), strength);
    DatabaseTeamRatings* ratings[kTeamLevelCount] = {
        &mRatings[kTeamLevelMajor], &mRatings[kTeamLevelAAA], &mRatings[kTeamLevelAA],
        &mRatings[kTeamLevelA]};
    int teamLevel = lbl_8061930C->GetTeamLevel(key);
    ShowTeamRatings(mBar->Get("RATINGS", true)->AsGroup(), ratings[teamLevel], key, 1);
    int rank = ratings[teamLevel]->GetOverallRank(key);
    mBar->GetPath("RATINGS/OVERALL/RATING")->AsText()->SetText(GetOrdinalText(rank));
    cPlayoffSeries series;
    unsigned short text[400];
    cFEGroup* bottom = mBar->Get("BOTTOM", true)->AsGroup();
    cFEGridGroup* grid = bottom->Get("RUN", true)->AsGridGroup();
    int round;
    if (level == kTeamLevelMajor) {
        grid->SetRowCount(3, false);
        round = PLAYOFF_ROUND_DIVISION;
    } else {
        grid->SetRowCount(2, false);
        round = PLAYOFF_ROUND_LEAGUE;
    }
    int row = 0;
    int index = -1;
    int found = FindPlayoffSeries(&series, &index, round, key);
    if (found) {
        unsigned int loser = 0;
        do {
            if (series.GetWinner(&loser) == key)
                USTR_sprintf(text, lbl_8061977C->GetText(18112),
                             lbl_8061977C->GetText(GetTeamName2IdByKey(loser)));
            else
                USTR_sprintf(text, lbl_8061977C->GetText(18113),
                             lbl_8061977C->GetText(GetTeamName2IdByKey(series.GetWinner(&loser))));
            grid->SetCellText(row, 1, text, FEELEMENT_TEXT);
            int half = round == PLAYOFF_ROUND_LEAGUE ? index % 2 : 0;
            grid->SetCellValue(row, 0, GetChampionsRoundText(round, series.mLeague, half),
                               FEELEMENT_TEXT);
            ++round;
            ++row;
            if (round <= PLAYOFF_ROUND_FINAL)
                found = FindPlayoffSeries(&series, &index, round, key);
        } while (found && round <= PLAYOFF_ROUND_FINAL);
        grid->SetRowCount(row, false);
        bottom->Get("ELIMINATED", true)->SetVisible(false);
    } else {
        grid->SetRowCount(0, false);
        bottom->Get("ELIMINATED", true)->SetVisible(true);
    }
}

// Fills the standings of the team's division, with the user's own team marked. Not in the playoffs.
void cFEFTeamGoals::ShowStandings() {
    char text[100];
    if (cSeason::Get()->IsPlayoffs())
        return;
    cDatabaseTableManager* tables = lbl_8061930C;
    unsigned int organization = tables->GetLabelRowWord(0);
    unsigned int key = GetAffiliate(organization, mLevel);
    int division = tables->ReadLookupIntByKey(TEAM_DIVISION, key);
    int league = tables->ReadLookupIntByKey(TEAM_LEAGUE, key);
    cDivisionStandings& standings = GetDivisionStandings(division, 0);
    float percentage = 0.0f;
    int count = standings.GetCount();
    cFEGroup* group = Get("STANDINGS", true)->AsGroup();
    cFEGridGroup* grid = group->Get("CELL", true)->AsGridGroup();
    grid->SetRowCount(count + 1, false);
    group->Get("DIVISIONVAL", true)
        ->AsText()
        ->SetText(lbl_8061977C->GetText(GetDivisionText(division)));
    for (int i = 0; i < count; ++i) {
        unsigned int team = standings[i].mTeam;
        tables->ReadLookupTextByKey(TEAMTEXT_ABBREVIATION, team, text);
        grid->SetCellText(i + 1, 0, text, FEELEMENT_TEXT_BUTTON);
        int wins;
        int losses;
        if (HasLeagueHalves(league)) {
            // These two columns count the games that the schedule marks.
            wins = tables->ReadLookupPairIntByKey(TEAM_RECORD_ROW_MARKED_WINS, team, 1);
            losses = tables->ReadLookupPairIntByKey(TEAM_RECORD_ROW_MARKED_LOSSES, team, 1);
        } else {
            wins = (int)tables->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, team, 1);
            losses = (int)tables->ReadLookupPairFloatByKey(TEAM_RECORD_LOSSES, team, 1);
        }
        percentage = lbl_8061930C->ReadLookupPairFloatByKey(TEAM_RECORD_WIN_PERCENTAGE, team, 1);
        sprintf(text, "%d", wins);
        grid->SetCellText(i + 1, 1, text, FEELEMENT_TEXT_BUTTON);
        sprintf(text, "%d", losses);
        grid->SetCellText(i + 1, 2, text, FEELEMENT_TEXT_BUTTON);
        sprintf(text, "%.3f", percentage);
        grid->SetCellText(i + 1, 3, DropLeadingZero(text), FEELEMENT_TEXT_BUTTON);
        sprintf(text, "%.1f", standings[i].mGamesBehind);
        grid->SetCellText(i + 1, 4, text, FEELEMENT_TEXT_BUTTON);
        if (IsAffiliate(organization, team))
            grid->SetRowSelected(i + 1, true);
        else
            grid->SetRowSelected(i + 1, false);
    }
}

// The popup about the goals was answered: goes on, and counts one more season with the club, from 0
// again after the thirtieth.
void cFEFTeamGoals::OnGoalsAccepted(int choice, cFEMenuScreen* screen) {
    screen->SetUnk130(1);
    cFEManager::Get()->GoToNextScreen(screen);
    if (!IsManagerFired()) {
        unsigned int team = lbl_8061930C->GetLabelRowWord(0);
        int years = lbl_8061930C->ReadPayloadValueByKey(ORG_NUMYEARSIN, team);
        lbl_8061930C->WritePayloadValueByKey(ORG_NUMYEARSIN, team, years == 29 ? 0 : years + 1);
    }
}

// Shows the goals of another team.
void cFEFTeamGoals::Unk230(int value, int value2) {
    mLevel = value;
    mTeam = cFESettings::FindTeam(value2);
    ShowTeam();
}

// The buttons, and the team of the left bar when it can be changed, are lit only while the screen
// has the controller.
void cFEFTeamGoals::SetEnabled(bool enabled) {
    cFEMenuScreen::SetEnabled(enabled);
    Get("BUTTONS", true)->SetHighlighted(enabled);
    if (mCanChangeTeam)
        mBar->Get("TEAMSG", true)->SetHighlighted(enabled);
}

// Stops loading pictures.
void cFEFTeamGoals::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// Goes on: an owner hires the staff next, a manager turns between the four teams of the club and the
// goals of the chosen one.
void cFEFTeamGoals::OnNavBar(int command, int pad) {
    if (!command) {
        if (cFESettings::Get()->IsOwner()) {
            cFEScreenName name;
            name = "STAFF";
            cFEManager::Get()->GoToScreen(name.mText, this);
        } else {
            FrontendAudio::Get()->Play(163);
            if (mPage == PAGE_ORGANIZATION)
                ShowPage(PAGE_CHOICE);
            else
                ShowPage(PAGE_ORGANIZATION);
        }
    }
}

// Shows which of the three years of the long goals this is.
void cFEFTeamGoals::ShowYear() {
    char text[32];
    cDatabaseTableManager* tables = lbl_8061930C;
    int year = tables->CountLabelRows()
                   ? tables->ReadPayloadValueByKey(ORG_NUMYEARSIN, tables->GetLabelRowWord(0)) % 3
                   : 0;
    sprintf(text, "%d", year + 1);
    Find("YEAR_CUR", true)->AsText()->SetText(text);
    sprintf(text, "%d", 3);
    Find("YEAR_TOTAL", true)->AsText()->SetText(text);
}

// The time of the waiting box is over: it may close, and the season of the franchise ends.
void cFEFTeamGoals::OnWaitOver(cFEMenuScreen* screen) {
    cFEPopup* popup = (cFEPopup*)cFEManager::Get()->FindScreen("POPUP");
    popup->SetCloseSound(0);
    popup->EndWait();
    cSeason::Get()->End(1);
}

// The waiting box has closed: goes back.
void cFEFTeamGoals::OnBackWaitDone(cFEMenuScreen* screen) {
    screen->SetUnk130(1);
    cFEScreenName name;
    if (cFESettings::Get()->IsOwner() == true)
        name = "OWNER_BACK";
    else
        name = "BACK";
    cFEManager::Get()->GoToScreen(name.mText, screen);
}
