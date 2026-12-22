// feseasonoverlay.cpp: asks the user what to do when the season stops. See feseasonoverlay.h.
#include "common/frontend/feseasonoverlay.h"

#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/leagues.h"
#include "common/database/ownerfinances.h"
#include "common/database/season.h"
#include "common/database/teamrecords.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feutil.h"
#include "realcore/realstd/ustr.h"
#include "unk/calendar.h"

#include <stdlib.h>

// Set when the menus are left to run by themselves: questions are answered without the user.
extern int lbl_8061A48C;

// Carries a trade out and puts the rosters of both clubs in order.
extern "C" void fn_80546258(const DatabaseLinkRow* trade);
// Has the computer put the rosters of an organization in order.
extern "C" void fn_8055EAFC(unsigned int organization);
// Shows a box again that was set aside.
extern "C" void fn_80132630(cFEPopup* popup, int index);
// Set up the screen that shows a trade: its two organizations, and one of the players who go.
extern "C" void fn_80523824(cFEOverlay* screen, cFEMenuScreen* owner, int unk1, cFEPopupCallback callback,
                            unsigned int organization0, unsigned int organization1, int rows);
extern "C" void fn_80523C94(cFEOverlay* screen, unsigned int player, bool isSecond, int row,
                            unsigned int team);

// Finds the popup that asks the questions.
void cFESeasonOverlay::Init()
{
    cFEOverlay::Init();
    mPopup = (cFEPopup*)cFEManager::Get()->GetScreen("POPUP");
    mProblem = 0;
    mTeam = 0;
}

// Shows what comes up before the games of a day: a player who is healthy again, a trade, a date. The
// days wait for two more checks after the season has gone on.
int cFESeasonOverlay::CheckBeforeDay(bool mayQuit)
{
    cSeason* season = cSeason::Get();
    mMayQuit = mayQuit;
    mStop = season->mStop;
    if (season->mState == SEASON_STOPPED) {
        switch (mStop) {
        case SEASON_STOP_OWNER_NEWS:
            ShowOwnerNews();
            break;
        case SEASON_STOP_ALL_STARS:
            ShowAllStars();
            break;
        case SEASON_STOP_TRADE_DEADLINE:
            ShowTradeDeadline();
            break;
        case SEASON_STOP_PLAYER_HEALED:
            ShowHealedPlayer();
            break;
        case SEASON_STOP_DISABLED_LIST:
            ShowDisabledPlayer();
            break;
        case SEASON_STOP_TRADE_OFFER:
            ShowTradeOffer();
            break;
        case SEASON_STOP_SPRING_TRAINING:
            ShowSpringTraining();
            break;
        case SEASON_STOP_END_OF_REGULAR_SEASON:
            if (!cFESettings::Get()->mData.mWasSeasonEndShown) {
                ShowEndOfRegularSeason();
                season->ClearStop();
                break;
            }
            mIsAsking = 0;
            return 0;
        case SEASON_STOP_END_OF_SPRING_TRAINING:
            if (!cFESettings::Get()->mData.mWasSpringTrainingEndShown) {
                ShowEndOfSpringTraining();
                season->ClearStop();
                break;
            }
            mIsAsking = 0;
            return 0;
        default:
            mIsAsking = 0;
            return 0;
        }
        mIsAsking = 1;
        return 1;
    }
    if (mIsAsking) {
        mIsAsking = 0;
        mWasAsking = 1;
        return 1;
    }
    if (mWasAsking) {
        mWasAsking = 0;
        return 1;
    }
    return 0;
}

// Shows what comes up in the games of a day or after them: an injury, a game that is rained out, the
// end of a part of the year. A rainout is only shown when one of the organization's clubs plays.
int cFESeasonOverlay::CheckAfterGames(bool mayQuit)
{
    cSeason* season = cSeason::Get();
    mMayQuit = mayQuit;
    mStop = season->mStop;
    if (season->mState == SEASON_STOPPED) {
        switch (mStop) {
        case SEASON_STOP_RAINOUT: {
            unsigned int organization = lbl_8061930C->GetLabelRowWord(0);
            unsigned int home = season->mMovedGame.mHome;
            unsigned int away = season->mMovedGame.mAway;
            bool isUsers = IsAffiliate(organization, home) || IsAffiliate(organization, away);
            if (isUsers) {
                ShowRainout();
            } else {
                season->ClearStop();
                ContinueDays(mStop);
            }
            break;
        }
        case SEASON_STOP_INJURY:
            ShowInjury();
            break;
        case SEASON_STOP_TARGET_DAY:
            ShowLastDay();
            break;
        case SEASON_STOP_END_OF_REGULAR_SEASON:
            if (!mayQuit && !cFESettings::Get()->mData.mWasSeasonEndShown) {
                ShowEndOfRegularSeason();
                season->ClearStop();
                break;
            }
            mIsAsking = 0;
            return 0;
        case SEASON_STOP_END_OF_PLAYOFFS:
            if (mayQuit && !cFESettings::Get()->mData.mWasPlayoffsEndShown) {
                ShowEndOfPlayoffs();
                season->ClearStop();
                break;
            }
            mIsAsking = 0;
            return 0;
        case SEASON_STOP_END_OF_SPRING_TRAINING:
            if (mayQuit && !cFESettings::Get()->mData.mWasSpringTrainingEndShown) {
                ShowEndOfSpringTraining();
                season->ClearStop();
                break;
            }
            mIsAsking = 0;
            return 0;
        case SEASON_STOP_PLAYER_HEALED:
            ShowHealedPlayer();
            break;
        case SEASON_STOP_DISABLED_LIST:
            ShowDisabledPlayer();
            break;
        default:
            mIsAsking = 0;
            return 0;
        }
        mIsAsking = 1;
        return 1;
    }
    if (mIsAsking) {
        mIsAsking = 0;
        mWasAsking = 1;
        return 1;
    }
    if (mWasAsking) {
        mWasAsking = 0;
        return 1;
    }
    return 0;
}

// Tells that one of the user's players is hurt or suspended, and for how long. There is a text for an
// injury that the player does not come back from before the season is over.
void cFESeasonOverlay::ShowInjury()
{
    unsigned short name[100];
    unsigned short text[200];
    cSeason* season = cSeason::Get();
    cDatabaseTableManager* database = lbl_8061930C;
    unsigned int player = season->GetPlayer();
    int injury = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYTYPE, player);
    int days = database->ReadAuxiliaryIntByKey(PLAYERATTRIB_INJURYDURATION, player);
    FormatPlayerName(name, player, FENAME_INITIAL);
    bool withDate = mMayQuit != 0;
    if (injury == INJURY_SUSPENDED) {
        USTR_sprintf(text, lbl_8061977C->GetText(0x4647), name, days);
    } else {
        int day = season->GetCurrentDay();
        int daysLeft = cSeason::Get()->mCalendar->GetLastDay() - day;
        int textId = 0x4556;
        if (days >= daysLeft) {
            if (season->IsSpringTraining())
                textId = 0x4D52;
            else
                textId = 0x4D50;
        }
        USTR_sprintf(text, lbl_8061977C->GetText(textId), name,
                     lbl_8061977C->GetText(GetInjuryTextId(injury)), days);
    }
    GetPopup()->Set(this, OnInjuryAnswer, 0, text, 2, -1, 1, lbl_8061977C->GetText(0x4557),
                    lbl_8061977C->GetText(0x4558), 0, 0, withDate, false);
    GetPopup()->Open();
}

// Goes on, or leaves for the screen where the player's place on the roster can be filled.
void cFESeasonOverlay::OnInjuryAnswer(int choice, cFEMenuScreen* owner)
{
    cFEScreenName name;
    cFESeasonOverlay* overlay = (cFESeasonOverlay*)owner;
    switch (choice) {
    case 0:
        cSeason::Get()->Resume(1);
        overlay->ContinueDays(overlay->mStop);
        break;
    case 1:
        name = lbl_8061930C->IsPitcher(cSeason::Get()->GetPlayer()) ? "FIXROSTERSPIT" : "FIXROSTERSBAT";
        cFESettings::Get()->mData.SetUnk600(
            lbl_8061930C->GetTeamLevel(lbl_8061930C->GetPlayerTeam(cSeason::Get()->GetPlayer())));
        cSeason::Get()->ClearStop();
        owner->SetUnk130(1);
        cFEManager::Get()->GoToScreen(name, owner);
        break;
    }
}

// Tells that a player is healthy again or may play again. One who is still on a disabled list has his
// own message when he may leave it.
void cFESeasonOverlay::ShowHealedPlayer()
{
    unsigned short name[100];
    unsigned short text[1000];
    cSeason* season = cSeason::Get();
    cDatabaseTableManager* database = lbl_8061930C;
    unsigned int player = season->GetHealedPlayer();
    int injury = season->GetHealedInjury();
    unsigned int team = database->GetPlayerTeam(player);
    FormatPlayerName(name, player, FENAME_INITIAL);
    cFEPopup* popup = GetPopup();
    if (injury == INJURY_SUSPENDED)
        USTR_sprintf(text, lbl_8061977C->GetText(0x4648), name);
    else
        USTR_sprintf(text, lbl_8061977C->GetText(0x45C3), name);
    bool isDisabled = false;
    for (int list = 0; list <= 1; list++) {
        if (database->IsDisabledPlayer(team, list, player)) {
            isDisabled = true;
            break;
        }
    }
    if (isDisabled) {
        cSeason::Get()->ClearStop();
        ContinueDays(mStop);
    } else {
        if (!mMayQuit)
            popup->Set(this, OnHealedPlayerAnswer, 0, text, 2, -1, 1, lbl_8061977C->GetText(0x4E26),
                       lbl_8061977C->GetText(0x4E27), 0, 0, 0, false);
        else
            popup->Set(this, OnHealedPlayerAnswer, 0, text, 3, -1, 1, lbl_8061977C->GetText(0x4E26),
                       lbl_8061977C->GetText(0x4E27), lbl_8061977C->GetText(0x1A81), 0, 1, false);
        popup->Open();
    }
}

// Goes on with the player as he is, leaves for the roster screen, or goes on as if nothing had stopped
// the season.
void cFESeasonOverlay::OnHealedPlayerAnswer(int choice, cFEMenuScreen* owner)
{
    cFEScreenName name;
    cFESeasonOverlay* overlay = (cFESeasonOverlay*)owner;
    switch (choice) {
    case 0:
        cSeason::Get()->Resume(1);
        overlay->ContinueDays(overlay->mStop);
        break;
    case 1:
        owner->SetUnk130(1);
        name = lbl_8061930C->IsPitcher(cSeason::Get()->GetHealedPlayer()) ? "FIXROSTERSPIT"
                                                                          : "FIXROSTERSBAT";
        cFESettings::Get()->mData.SetUnk600(
            lbl_8061930C->GetTeamLevel(lbl_8061930C->GetPlayerTeam(cSeason::Get()->GetHealedPlayer())));
        cSeason::Get()->ClearStop();
        cFEManager::Get()->GoToScreen(name, owner);
        break;
    case 2:
        cSeason::Get()->ClearStop();
        overlay->ContinueDays(overlay->mStop);
        break;
    }
}

// Tells that a player has been on a disabled list for its 15 or 60 days and may leave it.
void cFESeasonOverlay::ShowDisabledPlayer()
{
    unsigned short name[100];
    unsigned short text[1000];
    cSeason* season = cSeason::Get();
    unsigned int player = season->GetListedPlayer();
    int list = season->GetDisabledList();
    FormatPlayerName(name, player, FENAME_INITIAL);
    cFEPopup* popup = GetPopup();
    int days = list == 0 ? 15 : 60;
    bool withDate = mMayQuit != 0;
    USTR_sprintf(text, lbl_8061977C->GetText(0x45C5), name, days);
    popup->Set(this, OnDisabledPlayerAnswer, 0, text, 2, -1, 1, lbl_8061977C->GetText(0x4557),
               lbl_8061977C->GetText(0x4558), 0, 0, withDate, false);
    popup->Open();
}

// Goes on, or leaves for the screen with the disabled lists.
void cFESeasonOverlay::OnDisabledPlayerAnswer(int choice, cFEMenuScreen* owner)
{
    cFEScreenName name;
    cFESeasonOverlay* overlay = (cFESeasonOverlay*)owner;
    switch (choice) {
    case 0:
        cSeason::Get()->Resume(1);
        overlay->ContinueDays(overlay->mStop);
        break;
    case 1:
        owner->SetUnk130(1);
        cFESettings::Get()->mData.SetUnk600(lbl_8061930C->GetTeamLevel(cSeason::Get()->GetListedTeam()));
        cSeason::Get()->ClearStop();
        name = "FIXROSTERSDL";
        cFEManager::Get()->GoToScreen(name, owner);
        break;
    }
}

// Shows any other text, with nothing to do but to read it.
void cFESeasonOverlay::ShowMessage(const unsigned short* text)
{
    bool withDate = mMayQuit != 0;
    GetPopup()->Set(this, OnMessageSeen, 0, text, 1, -1, 1, lbl_8061977C->GetText(0x26DE), 0, 0, 0, withDate,
                    false);
    GetPopup()->Open();
}

// Tells that the clubs of the all-star game are chosen.
void cFESeasonOverlay::ShowAllStars()
{
    if (!mMayQuit) {
        GetPopup()->Set(this, OnMessageSeen, 0, 0x11CA, 1, -1, 1, 0x26DE, 0, 0, 0, 0, false);
        GetPopup()->Open();
    } else {
        GetPopup()->Set(this, OnContinueAnswer, 0, 0x11CA, 2, -1, 1, 0x1A81, 0x1A80, 0, 0, 1, false);
        GetPopup()->Open();
    }
}

// Tells about the day after which no club may trade.
void cFESeasonOverlay::ShowTradeDeadline()
{
    if (!mMayQuit) {
        GetPopup()->Set(this, OnMessageSeen, 0, 0xFFA, 1, -1, 1, 0x26DE, 0, 0, 0, 0, false);
        GetPopup()->Open();
    } else {
        GetPopup()->Set(this, OnContinueAnswer, 0, 0xFFA, 2, -1, 1, 0x1A81, 0x1A80, 0, 0, 1, false);
        GetPopup()->Open();
    }
}

// Shows the trade that another club offers, with the players of both sides.
void cFESeasonOverlay::ShowTradeOffer()
{
    cFEOverlay* screen = (cFEOverlay*)cFEManager::Get()->GetScreen("TRADECONFIRM");
    DatabaseLinkRow* trade = &cSeason::Get()->mTradeOffer;
    unsigned int organization0 = lbl_8061930C->GetOrganization(GetDatabaseLinkSectionKey(trade, 0));
    unsigned int organization1 = lbl_8061930C->GetOrganization(GetDatabaseLinkSectionKey(trade, 1));
    unsigned int count0 = CountDatabaseLinkSectionWords(trade, 0);
    unsigned int count1 = CountDatabaseLinkSectionWords(trade, 1);
    fn_80523824(screen, this, 1, OnTradeOfferAnswer, organization0, organization1, MAX(count0, count1));
    for (int side = 0; side <= 1; side++) {
        bool isSecond = side;
        for (unsigned int i = 0; i < CountDatabaseLinkSectionWords(trade, side); i++)
            fn_80523C94(screen, GetDatabaseLinkSectionWord(trade, side, i), isSecond, i,
                        GetDatabaseLinkSectionKey(trade, side));
    }
    screen->Open();
}

// Goes on when the rosters are good enough to play with, and asks whether to repair them otherwise.
void cFESeasonOverlay::ShowRosters()
{
    cSeason* season = cSeason::Get();
    cFEPopup* popup = GetPopup();
    mTeam = 0;
    mProblem = 0;
    if (season->CheckUserRosters(&mTeam, &mProblem)) {
        if (season->mState == SEASON_STOPPED) {
            cSeason::Get()->Resume(1);
            ContinueDays(mStop);
        }
    } else {
        popup->Set(this, OnRostersAnswer, 0, 0x46D7, 2, -1, 1, 0x4DA6, 0x4558, 0, 0, 0, false);
        popup->Open();
    }
}

// Shows the box that another one took the place of.
void cFESeasonOverlay::ShowSavedPopup()
{
    fn_80132630(GetPopup(), 0);
    GetPopup()->Open();
}

// Shows a text of its own for the regular season and one for spring training. If the user may quit, it
// asks whether to go on; otherwise there is nothing to do but to read it.
void cFESeasonOverlay::Unk320(int phase)
{
    int textId = 0;
    switch (phase) {
    case SEASON_PHASE_REGULAR:
        textId = 0x38CD;
        break;
    case SEASON_PHASE_SPRING_TRAINING:
        textId = 0x38CC;
        break;
    }
    if (!mMayQuit)
        GetPopup()->Set(this, OnMessageSeen, 0, textId, 1, -1, 1, 0x26DE, 0, 0, 0, 0, false);
    else
        GetPopup()->Set(this, OnContinueAnswer, 0, textId, 2, -1, 1, 0x1A81, 0x1A80, 0, 0, 1, false);
    cFESettings::Get()->mData.mUnk558 = 1;
    GetPopup()->Open();
}

// Shows another text for each of the two phases, with nothing to do but to read it, and notes in the
// settings that the phase has had it.
void cFESeasonOverlay::Unk328(int phase)
{
    int textId = 0;
    switch (phase) {
    case SEASON_PHASE_REGULAR:
        textId = 0x3917;
        cFESettings::Get()->mData.mUnk55C = 1;
        break;
    case SEASON_PHASE_SPRING_TRAINING:
        textId = 0x3916;
        cFESettings::Get()->mData.mUnk560 = 1;
        break;
    }
    GetPopup()->Set(this, OnMessageSeen, 0, textId, 1, -1, 1, 0x26DE, 0, 0, 0, 0, false);
    GetPopup()->Open();
}

// Tells that a game is rained out, and the day it has moved to if it has one.
void cFESeasonOverlay::ShowRainout()
{
    unsigned short text[400];
    unsigned short teams[100];
    unsigned short date[100];
    unsigned short game[200];
    unsigned short newDate[100];
    cSeason* season = cSeason::Get();
    DatabaseLocaleResources* locale = lbl_8061977C;
    unsigned int home = season->mMovedGame.mHome;
    unsigned int away = season->mMovedGame.mAway;
    int newGame = season->mMovedGame.mNewGame;
    int oldDay = season->mMovedGame.mDay;
    int level = lbl_8061930C->GetTeamLevel(home);
    USTR_substitute2(teams, locale->GetText(0x2339), locale->GetText(GetTeamName1IdByKey(away)),
                     locale->GetText(GetTeamName1IdByKey(home)));
    PackedCalendarDate day = fn_80329FA0(oldDay);
    FormatDate(&day, date, 2);
    USTR_substitute2(game, locale->GetText(0x4632), date, teams);
    if (newGame >= 0) {
        PackedCalendarDate newDay = fn_80329FA0(lbl_8061930C->GetGameDay(newGame, level));
        FormatDate(&newDay, newDate, 2);
        USTR_substitute2(text, locale->GetText(0x4630), game, newDate);
    } else {
        USTR_substitute(text, locale->GetText(0x4631), game);
    }
    if (!mMayQuit) {
        GetPopup()->Set(this, OnMessageSeen, 0, text, 1, -1, 1, locale->GetText(0x26DE), 0, 0, 0, 0, false);
        GetPopup()->Open();
    } else {
        GetPopup()->Set(this, OnContinueAnswer, 0, text, 2, -1, 1, locale->GetText(0x1A81),
                    locale->GetText(0x1A80), 0, 0, 1, false);
        GetPopup()->Open();
    }
}

// Tells that the season of a level is over: the lowest level whose last day is not the one that was
// shown before, or the major leagues.
void cFESeasonOverlay::ShowLastDay()
{
    unsigned short text[100];
    unsigned short date[100];
    cDatabaseTableManager* database = lbl_8061930C;
    DatabaseLocaleResources* locale = lbl_8061977C;
    int singleA = database->CountGames(kTeamLevelA) - 1;
    int doubleA = database->CountGames(kTeamLevelAA) - 1;
    int tripleA = database->CountGames(kTeamLevelAAA) - 1;
    int major = database->CountGames(kTeamLevelMajor) - 1;
    int singleADay = database->GetGameDay(singleA, kTeamLevelA);
    int doubleADay = database->GetGameDay(doubleA, kTeamLevelAA);
    int tripleADay = database->GetGameDay(tripleA, kTeamLevelAAA);
    int majorDay = database->GetGameDay(major, kTeamLevelMajor);
    int day;
    int level;
    if (mLastDays[kTeamLevelA] < singleADay) {
        day = singleADay;
        level = kTeamLevelA;
        mLastDays[kTeamLevelA] = day;
    } else if (mLastDays[kTeamLevelAA] < doubleADay) {
        day = doubleADay;
        level = kTeamLevelAA;
        mLastDays[kTeamLevelAA] = day;
    } else if (mLastDays[kTeamLevelAAA] < tripleADay) {
        day = tripleADay;
        level = kTeamLevelAAA;
        mLastDays[kTeamLevelAAA] = day;
    } else {
        day = majorDay;
        level = kTeamLevelMajor;
        mLastDays[kTeamLevelMajor] = day;
    }
    int levelTextId = GetLevelText(level);
    PackedCalendarDate lastDay = fn_80329FA0(day);
    FormatDate(&lastDay, date, 2);
    if (level == kTeamLevelA) {
        unsigned short format[64];
        USTR_substitute2(format, locale->GetText(0x2334), locale->GetText(0x5D61), locale->GetText(0x11C7));
        USTR_substitute2(text, format, locale->GetText(levelTextId), date);
    } else {
        USTR_substitute2(text, locale->GetText(0x11C7), locale->GetText(levelTextId), date);
    }
    if (!mMayQuit) {
        GetPopup()->Set(this, OnMessageSeen, 0, text, 1, -1, 1, locale->GetText(0x26DE), 0, 0, 0, 0, false);
        GetPopup()->Open();
    } else {
        GetPopup()->Set(this, OnContinueAnswer, 0, text, 2, -1, 1, locale->GetText(0x1A81),
                    locale->GetText(0x1A80), 0, 0, 1, false);
        GetPopup()->Open();
    }
}

// Tells that the regular season is over, once a season.
void cFESeasonOverlay::ShowEndOfRegularSeason()
{
    GetPopup()->Set(this, OnEndSeen, 0, 0x3886, 1, -1, 1, 0x26DE, 0, 0, 0, 0, false);
    GetPopup()->Open();
    cFESettings::Get()->mData.mWasSeasonEndShown = 1;
}

// Tells that the playoffs are over, once a season.
void cFESeasonOverlay::ShowEndOfPlayoffs()
{
    GetPopup()->Set(this, OnEndSeen, 0, 0x3887, 1, -1, 1, 0x26DE, 0, 0, 0, 0, false);
    GetPopup()->Open();
    cFESettings::Get()->mData.mWasPlayoffsEndShown = 1;
}

// Tells that spring training starts.
void cFESeasonOverlay::ShowSpringTraining()
{
    GetPopup()->Set(this, OnMessageSeen, 0, 0x488D, 1, -1, 1, 0x26DE, 0, 0, 0, 0, false);
    GetPopup()->Open();
}

// Tells that spring training is over, once a season.
void cFESeasonOverlay::ShowEndOfSpringTraining()
{
    GetPopup()->Set(this, OnEndSeen, 0, 0x3885, 1, 300, 1, 0x26DE, 0, 0, 0, 0, false);
    GetPopup()->Open();
    cFESettings::Get()->mData.mWasSpringTrainingEndShown = 1;
}

// Turns the trade down, accepts it, or looks at it more closely. Without a user, it is as likely to be
// accepted as not.
void cFESeasonOverlay::OnTradeOfferAnswer(int choice, cFEMenuScreen* owner)
{
    cFESeasonOverlay* overlay = (cFESeasonOverlay*)owner;
    if (lbl_8061A48C)
        choice = rand() % 2 == 1;
    cSeason* season = cSeason::Get();
    switch (choice) {
    case 1:
        overlay->AcceptTrade();
        break;
    case 0:
        overlay->GetPopup()->ClearSaved();
        season->Resume(1);
        break;
    case 2:
        overlay->ReviewTrade();
        overlay->GetPopup()->ClearSaved();
        break;
    }
}

// Tells who has gone where in the trade.
void cFESeasonOverlay::ShowTrade()
{
    unsigned short text[1000];
    FormatTrade(text, &cSeason::Get()->mTradeOffer);
    GetPopup()->Set(this, OnTradeSeen, 0, text, 1, -1, 1, lbl_8061977C->GetText(0x26DE), 0, 0, 0, 0, false);
    GetPopup()->Open();
}

// Looks at the rosters, which the trade has changed.
void cFESeasonOverlay::OnTradeSeen(int choice, cFEMenuScreen* owner)
{
    cFESeasonOverlay* overlay = (cFESeasonOverlay*)owner;
    overlay->GetPopup()->ClearSaved();
    overlay->ShowRosters();
}

// Has the computer repair the rosters and goes on, or leaves for the screen where the user can.
void cFESeasonOverlay::OnRostersAnswer(int choice, cFEMenuScreen* owner)
{
    cFESeasonOverlay* overlay = (cFESeasonOverlay*)owner;
    cSeason* season = cSeason::Get();
    unsigned int organization = lbl_8061930C->GetLabelRowWord(0);
    cFEScreenName name;
    switch (choice) {
    case 0:
        fn_8055EAFC(organization);
        if (season->mState == SEASON_STOPPED) {
            cSeason::Get()->Resume(1);
            overlay->ContinueDays(overlay->mStop);
        }
        break;
    case 1:
        owner->SetUnk130(1);
        season->ClearStop();
        cFESettings::Get()->mData.SetUnk600(lbl_8061930C->GetTeamLevel(overlay->mTeam));
        name = GetRosterScreen(overlay->mProblem);
        cFEManager::Get()->GoToScreen(name, owner);
        break;
    }
}

// Hands the trade on to the screen where the user can change it.
void cFESeasonOverlay::ReviewTrade()
{
    SetUnk130(1);
    cFEScreenName name;
    name = "REVIEWTRADE";
    cSeason* season = cSeason::Get();
    season->ClearStop();
    cFESettings::Get()->mData.SetLinkRow(&season->mTradeOffer);
    cFEManager::Get()->GoToScreen(name, this);
}

// Makes the trade and tells who has gone where.
void cFESeasonOverlay::AcceptTrade()
{
    fn_80546258(&cSeason::Get()->mTradeOffer);
    ShowTrade();
}

// The user has read that a part of the year is over.
void cFESeasonOverlay::OnEndSeen(int choice, cFEMenuScreen* owner)
{
    ((cFESeasonOverlay*)owner)->CallDone();
}

// Calls the function that waits for that, if there is one.
void cFESeasonOverlay::CallDone()
{
    if (mDoneCallback)
        mDoneCallback();
}

// The user has read the message: the season goes on.
void cFESeasonOverlay::OnMessageSeen(int choice, cFEMenuScreen* owner)
{
    cFESeasonOverlay* overlay = (cFESeasonOverlay*)owner;
    overlay->OnStopSeen(overlay->mStop);
    cSeason::Get()->ClearStop();
    overlay->ContinueDays(overlay->mStop);
}

// Goes on with the days or ends the run.
void cFESeasonOverlay::OnContinueAnswer(int choice, cFEMenuScreen* owner)
{
    cFESeasonOverlay* overlay = (cFESeasonOverlay*)owner;
    cSeason::Get()->ClearStop();
    switch (choice) {
    case 0:
        overlay->ContinueDays(overlay->mStop);
        break;
    case 1:
        overlay->QuitDays(overlay->mStop);
        break;
    }
}

// Gives the screen where a problem of a roster can be put right. The other problems have none.
const char* cFESeasonOverlay::GetRosterScreen(int problem)
{
    switch (problem) {
    case ROSTER_TOO_FEW_STARTERS:
    case ROSTER_NO_CLOSER:
        return "FIXROSTERSPIT";
    case ROSTER_POSITION_OPEN:
        return "FIXROSTERSBAT";
    case ROSTER_DISABLED_TOO_LONG:
        return "FIXROSTERSDL";
    }
    return "";
}

// Tells the owner that the club owes 5 or 10 million, or that a day has brought in a lot. The last line
// turns this news off.
void cFESeasonOverlay::ShowOwnerNews()
{
    unsigned short text[200];
    unsigned short money[12];
    int alert = lbl_8061930C->GetOwnerFinances()->TakeAlert(1);
    float amount = 0.0f;
    switch (alert) {
    case 0x594B:
    case 0x594C:
        amount = -5000000.0f;
        break;
    case 0x594D:
    case 0x594E:
        amount = -10000000.0f;
        break;
    }
    USTR_substitute(text, lbl_8061977C->GetText(alert), FormatMoney(money, amount, 0, 3));
    if (!mMayQuit)
        GetPopup()->Set(this, OnOwnerNewsSeen, 0, text, 2, -1, 1, lbl_8061977C->GetText(0x63C),
                    lbl_8061977C->GetText(0x59F9), 0, 0, 0, false);
    else if (alert == 0x59FA)
        GetPopup()->Set(this, OnOwnerNewsSeen, 0, text, 2, -1, 1, lbl_8061977C->GetText(0x63C),
                    lbl_8061977C->GetText(0x59F9), 0, 0, 0, false);
    else
        GetPopup()->Set(this, OnOwnerNewsAnswer, 0, text, 3, -1, 1, lbl_8061977C->GetText(0x1A81),
                    lbl_8061977C->GetText(0x1A80), lbl_8061977C->GetText(0x59F9), 0, 0, false);
    GetPopup()->Open();
}

// Goes on, goes back to the screen before, or turns the owner's news off and goes on.
void cFESeasonOverlay::OnOwnerNewsAnswer(int choice, cFEMenuScreen* owner)
{
    cFEScreenName name;
    cFESeasonOverlay* overlay = (cFESeasonOverlay*)owner;
    switch (choice) {
    case 0:
        cSeason::Get()->Resume(1);
        overlay->ContinueDays(overlay->mStop);
        break;
    case 1:
        name = "BACK";
        cSeason::Get()->ClearStop();
        owner->SetUnk130(1);
        cFEManager::Get()->GoToScreen(name, owner);
        break;
    case 2:
        lbl_8061930C->GetSavedGameOptions()->mHasOwnerNews = 0;
        cSeason::Get()->Resume(1);
        overlay->ContinueDays(overlay->mStop);
        break;
    }
}

// Goes on, with the owner's news turned off for the second line.
void cFESeasonOverlay::OnOwnerNewsSeen(int choice, cFEMenuScreen* owner)
{
    cFESeasonOverlay* overlay = (cFESeasonOverlay*)owner;
    switch (choice) {
    case 0:
        cSeason::Get()->Resume(1);
        overlay->ContinueDays(overlay->mStop);
        break;
    case 1:
        lbl_8061930C->GetSavedGameOptions()->mHasOwnerNews = 0;
        cSeason::Get()->Resume(1);
        overlay->ContinueDays(overlay->mStop);
        break;
    }
}
