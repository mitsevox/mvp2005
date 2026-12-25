#include "common/frontend/screens/feftodaysgame.h"

#include "common/audio/audio.h"
#include "common/calendar.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaseemailkinds.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/ingameteam.h"
#include "common/database/leagues.h"
#include "common/database/season.h"
#include "common/database/teamrecords.h"
#include "common/frontend/febeastmomentumlogic.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/femeter.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/feshape.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/ondemandmanager.h"
#include "common/frontend/screens/feftopbar.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>

// Starts with nothing looked up or chosen.
cFEFTodaysGame::cFEFTodaysGame(const char* name, bool visible, bool enabled, int x, int y,
                               int width, int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mGame = kNoGame;
    mTeam = 0;
    mOpponent = 0;
    mRank = 0;
    mOpponentRank = 0;
    mPage = 0;
    mGameKind = 0;
    mPlayerInfoBar = 0;
    mLineupGrid = 0;
    mSpin = 0;
    mMatchupGrid = 0;
    mUserTeamLogo = 0;
    mWordmark = 0;
    mColorBar = 0;
    mGradient = 0;
    mLargeFace = 0;
    mFace = 0;
    mGameImpact = 0;
    mHasPlayed = true;
    mRow = 0;
}

// Has nothing of its own to find in the layout.
void cFEFTodaysGame::Init() {
    cFEMenuScreen::Init();
}

// Stops loading pictures.
void cFEFTodaysGame::OnExit() {
    cFEMenuScreen::OnExit();
    cOnDemandManager::Get()->CancelLoads();
}

// Finds the parts of the screen and shows the matchup of the user's next game.
void cFEFTodaysGame::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    navBar->Attach(this);
    navBar->AddBack();
    mPlayerInfoBar = (cFEPlayerInfoBar*)cFEManager::Get()->GetScreen("PLAYERINFOBAR");
    mPlayerInfoBar->ShowPlayers(0, 0, false, STATS_THIS_YEAR, Unk804A7284, 0, false, true, true,
                                false);
    mGameImpact = GetPath("ANIMFROMRIGHT1/MAIN/TEAMMATCHUP/GAMEIMPACT")->AsGroup();
    mGameImpact->SetVisible(false);
    FindGame(cFESettings::Get()->mData.GetUnk600Payload());
    cFEGroup* pitchTypes = Get("MAIN", true)
                               ->AsGroup()
                               ->Get("STARTER", true)
                               ->AsGroup()
                               ->Get("PITCHTYPES", true)
                               ->AsGroup();
    RefillTextList(pitchTypes->Get("LONG1", true)->AsTextList());
    RefillTextList(pitchTypes->Get("LONG2", true)->AsTextList());
    RefillTextList(pitchTypes->Get("LONG3", true)->AsTextList());
    RefillTextList(pitchTypes->Get("LONG4", true)->AsTextList());
    RefillTextList(pitchTypes->Get("LONG5", true)->AsTextList());
    RefillTextList(pitchTypes->Get("ABBRLIST", true)->AsTextList());
    cOnDemandManager::Get()->SetFileLimit(9);
    cFEGroup* main = Get("MAIN", true)->AsGroup();
    mLineupGrid = main->GetPath("LINEUP/LINEUP")->AsGridGroup();
    mMatchupGrid = main->GetPath("TEAMMATCHUP/MATCHGRID")->AsGridGroup();
    mSpin = Get("CONTROLS", true)->AsGroup()->Get("SG1", true)->AsSpinGroup();
    mSpin->SetHighlighted(true);
    mLargeFace = main->Get("LARGEFACE", false)->AsShape();
    mFace = main->Get("FACE", true)->AsShape();
    ShowOpponent();
    ShowPage(PAGE_MATCHUP);
}

// Finds the game that the given team has today: the all-star game, for the team of its league, or
// one of its own. Without a game the screen only says so.
void cFEFTodaysGame::FindGame(int team) {
    cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
    mTeam = team;
    int level = lbl_8061930C->GetTeamLevel(team);
    mGame = calendar->FindFirstGame(cSeason::Get()->GetCurrentDay(), level);
    int allStarGame = calendar->FindAllStarGame(level);
    Get("ALLSTARGAME", true)->SetVisible(false);
    if (allStarGame != kNoGame && !cSeason::Get()->IsPlayoffs() &&
        lbl_8061930C->GetGameDay(allStarGame, level) == cSeason::Get()->mDay) {
        mGameKind = ALL_STAR_GAME;
        Get("ALLSTARGAME", true)->SetVisible(true);
        mTeam = GetAllStarTeam(lbl_8061930C->ReadLookupIntByKey(TEAM_LEAGUE, mTeam));
        mGameImpact->SetVisible(false);
    } else if (calendar->HasGame(cSeason::Get()->GetCurrentDay(), mTeam) == true) {
        mGame = calendar->FindGame(cSeason::Get()->GetCurrentDay(), mTeam);
        mGameKind = TEAM_GAME;
    } else {
        mGameKind = NO_GAME;
        mGame = kNoGame;
    }
    if (mGame != kNoGame) {
        mOpponent = calendar->GetOpponent(level, mGame, mTeam);
        if (mGameKind != ALL_STAR_GAME) {
            DatabaseTeamRatings ratings;
            ratings.Load(level);
            mRank = ratings.GetOverallRank(mTeam);
            mOpponentRank = ratings.GetOverallRank(mOpponent);
        }
        Get("LEFTBAR", true)->SetVisible(true);
        Get("SIDEART", true)->SetVisible(true);
        Get("CONTROLS", true)->SetVisible(true);
        Get("MAIN", true)->SetVisible(true);
        Get("NOGAMES", true)->SetVisible(false);
    } else {
        unsigned short text[100];
        mOpponent = 0;
        ((cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR"))->Remove(3);
        Get("LEFTBAR", true)->SetVisible(false);
        Get("SIDEART", true)->SetVisible(false);
        Get("CONTROLS", true)->SetVisible(false);
        Get("MAIN", true)->SetVisible(false);
        cFEText* noGames = Get("NOGAMES", true)->AsText();
        DatabaseLocaleResources* locale = lbl_8061977C;
        const unsigned short* format = locale->GetText(9611);
        USTR_sprintf(text, format, locale->GetText(GetTeamName1IdByKey(mTeam)));
        noGames->SetText(text);
        noGames->SetVisible(true);
    }
}

// Another team was chosen: shows its game.
void cFEFTodaysGame::Unk230(int value, int team) {
    FindGame(team);
    ShowOpponent();
    ShowPage(mPage);
}

// Hides the picture of a player that does not belong to what the screen shows now.
void cFEFTodaysGame::Update() {
    cFEMenuScreen::Update();
    if (mLargeFace->mVisible && mPage != PAGE_STARTER)
        mLargeFace->SetVisible(false);
    if (mFace->mVisible && (mPage == PAGE_MATCHUP || mPage == PAGE_STARTER))
        mFace->SetVisible(false);
}

// Turns to the page before or after, around from the last lineup to the matchup.
void cFEFTodaysGame::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == Get("CONTROLS", true)->AsGroup()->Get("SG1", true)->AsSpinGroup()) {
        if (next == true) {
            if (mPage < PAGE_LINEUP_VS_LEFT)
                ShowPage(mPage + 1);
            else
                ShowPage(PAGE_MATCHUP);
        } else {
            if (mPage > PAGE_MATCHUP)
                ShowPage(mPage - 1);
            else
                ShowPage(PAGE_LINEUP_VS_LEFT);
        }
        ShowOpponent();
    }
    mRow = 0;
}

// Button 3 opens the bar with what is known about a player, the starter or the selected
// batter, and closes it again. The league and the days stay as they are while it is open.
void cFEFTodaysGame::OnNavBar(int command, int pad) {
    if (command == 0) {
        cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
        cFEFTopBar* topBar = (cFEFTopBar*)cFEManager::Get()->GetScreen("FTOPBAR");
        FrontendAudio::Get()->Play(157);
        if (mPlayerInfoBar->mVisible) {
            mPlayerInfoBar->SelectSide(2, false);
            navBar->Add(3, 6703, 0);
            mPlayerInfoBar->SetVisible(false);
            mLineupGrid->SetEnabled(true);
            mSpin->SetEnabled(true);
            topBar->LockLeague(false);
        } else {
            if (mPage == PAGE_STARTER) {
                mPlayerInfoBar->SetPlayer2(lbl_8061930C->GetNextStarter(mOpponent));
                mPlayerInfoBar->SelectSide(1, false);
                mPlayerInfoBar->SetVisible(true);
            } else {
                mPlayerInfoBar->SetPlayer2(
                    lbl_8061930C->GetBatter(mOpponent, mLineup, mLineupGrid->GetRow()));
                mPlayerInfoBar->SelectSide(1, false);
                mPlayerInfoBar->SetVisible(true);
                mLineupGrid->SetEnabled(false);
            }
            mSpin->SetEnabled(false);
            navBar->Add(3, 14242, 0);
            topBar->LockLeague(true);
        }
    }
}

// Selects the batter that the pointer is on and shows the ratings, unless the player
// information bar is open.
bool cFEFTodaysGame::OnPointer(cFEElement* element, int cell, int row, int column) {
    cFEGridGroup* lineup = mLineupGrid;
    if (lineup == element && !mPlayerInfoBar->mVisible) {
        cFEGroup* info = Get("INFOGROUP", true)->AsGroup();
        lineup->SetRow(row);
        ShowBatterRatings(info, lbl_8061930C->GetBatter(mOpponent, mLineup, row), 2, true);
        if (row != mRow) {
            FrontendAudio::Get()->Play(153);
            mRow = row;
        }
        return true;
    }
    return false;
}

// Turns to the page before, unless the player information bar is open.
bool cFEFTodaysGame::OnLeft(int pad) {
    if (!mOpponent || mPlayerInfoBar->mVisible)
        return false;
    mSpin->OnPrevious(true);
    return true;
}

// Stops turning to the page before.
bool cFEFTodaysGame::OnLeftReleased(int pad) {
    if (!mOpponent || mPlayerInfoBar->mVisible)
        return false;
    mSpin->OnPreviousReleased();
    return true;
}

// Turns to the page after, unless the player information bar is open.
bool cFEFTodaysGame::OnRight(int pad) {
    if (!mOpponent || mPlayerInfoBar->mVisible)
        return false;
    mSpin->OnNext(true);
    return true;
}

// Stops turning to the page after.
bool cFEFTodaysGame::OnRightReleased(int pad) {
    if (!mOpponent || mPlayerInfoBar->mVisible)
        return false;
    mSpin->OnNextReleased();
    return true;
}

// Goes up a batter in a lineup, or up in the list of games played.
bool cFEFTodaysGame::OnUp(int pad) {
    if (!mOpponent)
        return false;
    if (mPage >= PAGE_LINEUP_DH_VS_RIGHT && mPage <= PAGE_LINEUP_VS_LEFT) {
        if (mPlayerInfoBar->mVisible)
            return false;
        cFEGroup* info = Get("INFOGROUP", true)->AsGroup();
        mLineupGrid->OnUp();
        int row = mLineupGrid->GetRow();
        ShowBatterRatings(info, lbl_8061930C->GetBatter(mOpponent, mLineup, row), 2, true);
        return true;
    }
    if (mPage == PAGE_MATCHUP) {
        if (mHasPlayed) {
            mMatchupGrid->OnUp();
            mMatchupGrid->SetHighlighted(true);
        }
        return true;
    }
    return false;
}

// Stops going up.
bool cFEFTodaysGame::OnUpReleased(int pad) {
    if (!mOpponent)
        return false;
    if (mPage >= PAGE_LINEUP_DH_VS_RIGHT && mPage <= PAGE_LINEUP_VS_LEFT) {
        mLineupGrid->OnUpReleased();
        return true;
    }
    if (mPage == PAGE_MATCHUP) {
        if (mHasPlayed) {
            mMatchupGrid->OnUpReleased();
            mMatchupGrid->SetHighlighted(true);
        }
        return true;
    }
    return false;
}

// Goes down a batter in a lineup, or down in the list of games played.
bool cFEFTodaysGame::OnDown(int pad) {
    if (!mOpponent)
        return false;
    if (mPage >= PAGE_LINEUP_DH_VS_RIGHT && mPage <= PAGE_LINEUP_VS_LEFT) {
        if (mPlayerInfoBar->mVisible)
            return false;
        cFEGroup* info = Get("INFOGROUP", true)->AsGroup();
        mLineupGrid->OnDown();
        int row = mLineupGrid->GetRow();
        ShowBatterRatings(info, lbl_8061930C->GetBatter(mOpponent, mLineup, row), 2, true);
        return true;
    }
    if (mPage == PAGE_MATCHUP) {
        if (mHasPlayed) {
            mMatchupGrid->OnDown();
            mMatchupGrid->SetHighlighted(true);
        }
        return true;
    }
    return false;
}

// Stops going down.
bool cFEFTodaysGame::OnDownReleased(int pad) {
    if (!mOpponent)
        return false;
    if (mPage >= PAGE_LINEUP_DH_VS_RIGHT && mPage <= PAGE_LINEUP_VS_LEFT) {
        mLineupGrid->OnDownReleased();
        return true;
    }
    if (mPage == PAGE_MATCHUP) {
        if (mHasPlayed) {
            mMatchupGrid->OnDownReleased();
            mMatchupGrid->SetHighlighted(true);
        }
        return true;
    }
    return false;
}

// Shows who the opponent is, in its pictures and colors, and when the game starts.
void cFEFTodaysGame::ShowOpponent() {
    if (mGameKind == NO_GAME)
        return;
    unsigned short text[52];
    int level = lbl_8061930C->GetTeamLevel(mOpponent);
    HoursAndMinutes time = MinutesToHoursAndMinutes(lbl_8061930C->GetGameTime(mGame, level));
    ShowOpponentTeam();
    cFEGroup* game = Get("TODAYSGAME", true)->AsGroup();
    mUserTeamLogo = game->Get("USERTEAMLOGO", true)->AsShapeList();
    mUserTeamLogo->SetLeague(level, false);
    mUserTeamLogo->SelectTeam(mOpponent, false);
    mWordmark = game->Get("WORDMARK", true)->AsShapeList();
    mWordmark->SelectTeam(mOpponent, false);
    mColorBar = game->Get("COLORBAR", true)->AsShapeList();
    mColorBar->SelectTeam(mOpponent, false);
    mGradient = game->Get("GRADIENT", true)->AsShapeList();
    mGradient->SelectTeam(mOpponent, false);
    FormatTime(&time, text);
    game->Get("TIME", true)->AsText()->SetText(text);
}

// Shows one page: the matchup of the two teams, the opponent's starting pitcher or one of its
// lineups. The players' pages have a button for the player information bar.
void cFEFTodaysGame::ShowPage(int page) {
    if (mGameKind == NO_GAME)
        return;
    cFEGroup* main = Get("MAIN", true)->AsGroup();
    cFEGroup* info = main->Get("INFOGROUP", true)->AsGroup();
    cFEGroup* starter = main->Get("STARTER", true)->AsGroup();
    cFEGroup* matchup = main->Get("TEAMMATCHUP", true)->AsGroup();
    cFEGroup* lineup = main->Get("LINEUP", true)->AsGroup();
    main->SetVisible(true);
    info->SetVisible(false);
    starter->SetVisible(false);
    matchup->SetVisible(false);
    lineup->SetVisible(false);
    mLargeFace->SetVisible(false);
    cFENavBar* navBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    if (mPage >= PAGE_STARTER && mPage <= PAGE_LINEUP_VS_LEFT)
        navBar->Remove(3);
    mPage = page;
    switch (page) {
    case PAGE_MATCHUP:
        ShowMatchup();
        matchup->SetVisible(true);
        if (mGameKind == ALL_STAR_GAME) {
            mGameImpact->SetVisible(false);
            Get("ALLSTARGAME", true)->SetVisible(true);
        } else {
            mGameImpact->SetVisible(true);
            Get("ALLSTARGAME", true)->SetVisible(false);
        }
        break;
    case PAGE_STARTER:
        navBar->Add(3, 6703, 0);
        ShowStarter();
        starter->SetVisible(true);
        info->Get("PITCHERINFOGRID", true)->SetVisible(true);
        info->Get("BATTERINFOGRID", true)->SetVisible(false);
        info->SetVisible(true);
        Get("ALLSTARGAME", true)->SetVisible(false);
        break;
    case PAGE_LINEUP_DH_VS_RIGHT:
        navBar->Add(3, 6703, 0);
        ShowLineup(LINEUP_DH_VS_RIGHT);
        lineup->SetVisible(true);
        info->Get("PITCHERINFOGRID", true)->SetVisible(false);
        info->Get("BATTERINFOGRID", true)->SetVisible(true);
        info->SetVisible(true);
        break;
    case PAGE_LINEUP_VS_RIGHT:
        navBar->Add(3, 6703, 0);
        ShowLineup(LINEUP_VS_RIGHT);
        lineup->SetVisible(true);
        info->Get("PITCHERINFOGRID", true)->SetVisible(false);
        info->Get("BATTERINFOGRID", true)->SetVisible(true);
        info->SetVisible(true);
        break;
    case PAGE_LINEUP_DH_VS_LEFT:
        navBar->Add(3, 6703, 0);
        ShowLineup(LINEUP_DH_VS_LEFT);
        lineup->SetVisible(true);
        info->Get("PITCHERINFOGRID", true)->SetVisible(false);
        info->Get("BATTERINFOGRID", true)->SetVisible(true);
        info->SetVisible(true);
        break;
    case PAGE_LINEUP_VS_LEFT:
        navBar->Add(3, 6703, 0);
        ShowLineup(LINEUP_VS_LEFT);
        lineup->SetVisible(true);
        info->Get("PITCHERINFOGRID", true)->SetVisible(false);
        info->Get("BATTERINFOGRID", true)->SetVisible(true);
        info->SetVisible(true);
        Get("ALLSTARGAME", true)->SetVisible(false);
        break;
    }
}

// Shows the opponent's momentum and ratings, which the all-star teams do not have.
void cFEFTodaysGame::ShowOpponentTeam() {
    Get("OPPMOMENTUM", true)->AsGroup()->SetVisible(true);
    if (mGameKind == TEAM_GAME) {
        float momentum = cFEBEASTMomentumLogic::Get()->GetMomentum(mOpponent);
        SetMeterValue(Get("OPPMOMENTUM", true)->AsGroup()->Get("METER", true)->AsGroup(), momentum);
    } else {
        Get("OPPMOMENTUM", true)->SetVisible(false);
    }
    cFEGroup* stats = Get("OPPSTATS", true)->AsGroup();
    if (mGameKind == TEAM_GAME) {
        DatabaseTeamRatings ratings;
        ratings.Load(lbl_8061930C->GetTeamLevel(mOpponent));
        ShowTeamRatings(stats, &ratings, mOpponent, 0);
        stats->SetVisible(true);
    } else {
        stats->SetVisible(false);
    }
}

// Shows the pitcher who starts for the opponent: who it is, this season's record and the ratings.
void cFEFTodaysGame::ShowStarter() {
    char text[400];
    char firstName[400];
    char lastName[400];
    unsigned short batsAndThrows[20];
    cDatabaseTableManager* tables = lbl_8061930C;
    unsigned int player = tables->GetNextStarter(mOpponent);
    cFEGroup* starter = Get("STARTER", true)->AsGroup();
    int set = GetLevelStatSet(lbl_8061930C->GetTeamLevel(mOpponent), true);
    tables->ReadAuxiliaryTextByKey(PLAYERTEXT_FIRSTNAME, player, firstName);
    tables->ReadAuxiliaryTextByKey(PLAYERTEXT_LASTNAME, player, lastName);
    int number = tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_JERSEYNUM, player);
    const char* position =
        GetPositionName(tables->ReadAuxiliaryIntByKey(PLAYERATTRIB_PRIMARY_POSITION, player));
    sprintf(text, "%s - %s %s - #%d", position, firstName, lastName, number);
    cFEText* name = starter->Get("NAME", true)->AsText();
    name->SetText(text);
    name->SetVisible(true);
    FormatBatsAndThrows(batsAndThrows, player);
    starter->Get("B/TVAL", true)->AsText()->SetText(batsAndThrows);
    int wins = tables->GetPitchingStat(PITCHING_WINS, player, set);
    int losses = tables->GetPitchingStat(PITCHING_LOSSES, player, set);
    sprintf(text, "%d-%d", wins, losses);
    starter->Get("WLVAL", true)->AsText()->SetText(text);
    float average = tables->GetPitchingAverage(PITCHING_EARNED_RUN_AVERAGE, player, set);
    FormatEarnedRunAverage(text, average);
    starter->Get("ERAVAL", true)->AsText()->SetText(text);
    sprintf(text, "%d",
            tables->GetPitchingSplitStat(PITCHING_STRIKEOUTS, player, set, ALL_STAT_SPLITS));
    starter->Get("KVAL", true)->AsText()->SetText(text);
    cFEGroup* info = Get("INFOGROUP", true)->AsGroup();
    mFace->SetVisible(false);
    ShowPitcherRatings(info, player, false, 0);
    cOnDemandManager::Get()->LoadFaceByKey(mLargeFace, player);
}

// Shows how much the fans care about the game, the games that the two teams have played this
// season, and the records and ranks of both.
void cFEFTodaysGame::ShowMatchup() {
    char text[400];
    cFEText* line = 0;
    cFEGroup* matchup = Get("TEAMMATCHUP", true)->AsGroup();
    cFEGroup* impact = matchup->Get("GAMEIMPACT", true)->AsGroup();
    cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
    impact->SetVisible(true);
    int interest = 0;
    if (mGameKind == TEAM_GAME)
        interest = cSeason::Get()->GetFanInterest(mGame, mTeam);
    sprintf(text, "%d/10", interest);
    int wins = 0;
    impact->Get("NUMBER", true)->AsText()->SetText(text);
    impact->Get("NUMBER1", true)->AsText()->SetText(text);
    int count = calendar->ListGamesPlayed(mGame, mTeam, mGamesPlayed, MAX_GAMES_PLAYED);
    if (count == 0) {
        mMatchupGrid->SetRowCount(1, false);
        mMatchupGrid->Init();
        mMatchupGrid->SetCellValue(0, 0, 16000, FEELEMENT_TEXT);
        mMatchupGrid->SetCellText(0, 1, " ", FEELEMENT_TEXT);
        mMatchupGrid->SetCellText(0, 2, " ", FEELEMENT_TEXT);
        mHasPlayed = false;
    } else {
        mMatchupGrid->SetRowCount(count, false);
        mMatchupGrid->Init();
        DatabaseLocaleResources* locale = lbl_8061977C;
        mHasPlayed = true;
        int level = lbl_8061930C->GetTeamLevel(mOpponent);
        for (int i = 0; i < count; ++i) {
            unsigned short result[100];
            unsigned short day[50];
            bool isWin;
            PackedCalendarDate date = GetDayDate(lbl_8061930C->GetGameDay(mGamesPlayed[i], level));
            int side = calendar->GetSide(level, mGamesPlayed[i], mTeam);
            int homeRuns = lbl_8061930C->GetGameRuns(mGamesPlayed[i], TEAM_HOME, level);
            int awayRuns = lbl_8061930C->GetGameRuns(mGamesPlayed[i], TEAM_AWAY, level);
            FormatDate(&date, day, FEDATE_NUMBERS);
            mMatchupGrid->SetCellText(i, 0, day, FEELEMENT_TEXT);
            if (side == TEAM_HOME) {
                isWin = homeRuns > awayRuns;
                const unsigned short* name =
                    locale->GetText(GetTeamName2Id(cFESettings::FindTeam(mTeam)));
                USTR_sprintf(result, locale->GetText(16002), name);
            } else {
                isWin = awayRuns > homeRuns;
                const unsigned short* name =
                    locale->GetText(GetTeamName2Id(cFESettings::FindTeam(mOpponent)));
                const unsigned short* format = locale->GetText(16003);
                USTR_sprintf(result, format, locale->GetText(3007), name);
            }
            mMatchupGrid->SetCellText(i, 1, result, FEELEMENT_TEXT);
            const unsigned short* outcome;
            if (isWin) {
                outcome = locale->GetText(6500);
                ++wins;
            } else {
                outcome = locale->GetText(6501);
            }
            const unsigned short* format = locale->GetText(16004);
            if (homeRuns > awayRuns)
                USTR_sprintf(result, format, outcome, homeRuns, awayRuns);
            else
                USTR_sprintf(result, format, outcome, awayRuns, homeRuns);
            mMatchupGrid->SetCellText(i, 2, result, FEELEMENT_TEXT);
        }
        mMatchupGrid->SetHighlighted(true);
    }
    cFEGroup* record = matchup->Get("SEASONRECORD", true)->AsGroup();
    int level = lbl_8061930C->GetTeamLevel(mTeam);
    cFEShapeList* logo = record->Get("TEAMLOGO2", true)->AsShapeList();
    logo->SetLeague(level, false);
    logo->SelectTeam(mOpponent, false);
    logo = record->Get("TEAMLOGO1", true)->AsShapeList();
    logo->SetLeague(level, false);
    logo->SelectTeam(mOpponent, false);
    logo = record->Get("TEAMLOGO3", true)->AsShapeList();
    logo->SetLeague(level, false);
    logo->SelectTeam(mTeam, false);
    logo = record->Get("TEAMLOGO4", true)->AsShapeList();
    logo->SetLeague(level, false);
    logo->SelectTeam(mTeam, false);
    if (level == kTeamLevelMajor && mGameKind != ALL_STAR_GAME) {
        record->Get("RANK", true)->SetVisible(true);
        line = record->Get("RANK1", true)->AsText();
        line->SetText(GetOrdinalText(mRank));
        line->SetVisible(true);
        line = record->Get("RANK2", true)->AsText();
        line->SetText(GetOrdinalText(mOpponentRank));
        line->SetVisible(true);
    } else {
        record->Get("RANK", true)->SetVisible(false);
        record->Get("RANK1", true)->SetVisible(false);
        record->Get("RANK2", true)->SetVisible(false);
    }
    int losses = count - wins;
    line = record->Get("RECORD1", true)->AsText();
    sprintf(text, "%d-%d", (int)lbl_8061930C->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, mTeam, 1),
            (int)lbl_8061930C->ReadLookupPairFloatByKey(TEAM_RECORD_LOSSES, mTeam, 1));
    line->SetText(text);
    line = record->Get("RECORD2", true)->AsText();
    sprintf(text, "%d-%d",
            (int)lbl_8061930C->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, mOpponent, 1),
            (int)lbl_8061930C->ReadLookupPairFloatByKey(TEAM_RECORD_LOSSES, mOpponent, 1));
    line->SetText(text);
    line = record->Get("VSOPP1", true)->AsText();
    sprintf(text, "%d-%d", wins, losses);
    line->SetText(text);
    line = record->Get("VSOPP2", true)->AsText();
    sprintf(text, "%d-%d", losses, wins);
    line->SetText(text);
}

// Shows one of the opponent's lineups: position, name, hands, home runs, batting average and
// freshness of each batter, and the ratings of the first.
void cFEFTodaysGame::ShowLineup(int lineup) {
    char text[400];
    unsigned short name[40];
    PlayerPosition position;
    unsigned int leadoff = 0;
    cFEGroup* info = Get("INFOGROUP", true)->AsGroup();
    mLineup = lineup;
    mLineupGrid->SetHighlightsRow(true);
    int set = GetLevelStatSet(lbl_8061930C->GetTeamLevel(mOpponent), true);
    for (int i = 0; i < NUM_LINEUP_SPOTS; ++i) {
        unsigned int player = lbl_8061930C->GetBatter(mOpponent, mLineup, i);
        if (i == 0)
            leadoff = player;
        sprintf(text, "%d", i + 1);
        mLineupGrid->SetCellText(i, 0, text, FEELEMENT_TEXT_BUTTON);
        lbl_8061930C->FindFielder(mOpponent, player, mLineup, &position);
        sprintf(text, "%s", GetLineupPositionName(position));
        mLineupGrid->SetCellText(i, 1, text, FEELEMENT_TEXT_BUTTON);
        FormatPlayerName(name, player, FENAME_INITIAL);
        mLineupGrid->SetCellText(i, 2, name, FEELEMENT_TEXT_BUTTON);
        FormatBatsAndThrows(name, player);
        mLineupGrid->SetCellText(i, 3, name, FEELEMENT_TEXT_BUTTON);
        sprintf(text, "%d",
                lbl_8061930C->GetBattingSplitStat(BATTING_HOME_RUNS, player, set, ALL_STAT_SPLITS));
        mLineupGrid->SetCellText(i, 4, text, FEELEMENT_TEXT_BUTTON);
        float average =
            lbl_8061930C->GetBattingAverage(BATTING_AVERAGE, player, set, ALL_STAT_SPLITS);
        FormatAverage(text, average);
        mLineupGrid->SetCellText(i, 5, DropLeadingZero(text), FEELEMENT_TEXT_BUTTON);
        sprintf(text, "%d%%", lbl_8061930C->GetFreshness(player));
        mLineupGrid->SetCellText(i, 6, text, FEELEMENT_TEXT_BUTTON);
    }
    mLineupGrid->SetRow(0);
    ShowBatterRatings(info, leadoff, 2, true);
}

// Goes on to the next screen.
bool cFEFTodaysGame::OnBack(int pad) {
    cFEManager::Get()->GoToNextScreen(this);
    return true;
}

// Leaves the name empty: the layout decides.
void cFEFTodaysGame::GetNextScreen(char* name) {
    name[0] = 0;
}

// Does nothing. The player information bar gets it to call.
void cFEFTodaysGame::Unk804A7284() {}
