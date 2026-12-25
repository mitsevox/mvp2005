#include "common/frontend/screens/festandings.h"

#include "common/audio/audio.h"
#include "common/clamp.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaselocale.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/ingamestate.h"
#include "common/database/leagues.h"
#include "common/database/playerlists.h"
#include "common/database/season.h"
#include "common/database/seasoncalendar.h"
#include "common/database/teamrecords.h"
#include "common/frontend/fegridgroup.h"
#include "common/frontend/feingame.h"
#include "common/frontend/femanager.h"
#include "common/frontend/fenavbar.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/fespingroup.h"
#include "common/frontend/festamps.h"
#include "common/frontend/fetext.h"
#include "common/frontend/feutil.h"
#include "common/frontend/screens/feftopbar.h"
#include "realcore/realstd/ustr.h"

#include <stdio.h>
#include <string.h>

// The groups of spring training: the places of a group in the ranking of its teams, from the first
// on.
int sSpringTeamCounts[] = { 6, 6, 6, 6, 6 };
int sSpringFirstTeams[] = { 0, 6, 0, 6, 12 };

// Starts with nothing looked up or chosen.
cFEStandings::cFEStandings(const char* name, bool visible, bool enabled, int x, int y, int width,
                           int height, int layer)
    : cFEMenuScreen(name, visible, enabled, x, y, width, height, layer) {
    mTeamSpin = 0;
    mTeamList = 0;
    mCell = 0;
    mFranchiseGroup = 0;
    mKind = KIND_SEASON;
    mStatSet = STATS_THIS_YEAR;
    mUnk154 = 0;
    mFirstColumn = 0;
    mIsFirstHalf = 0;
}

// Shows the standings. The stamp FE_STAMP_STANDINGS_FRANCHISE has a table that the teams can be
// turned through; every other stamp has the one that stays as it is.
void cFEStandings::OnEnter() {
    cFEMenuScreen::OnEnter();
    cFESettings* settings = cFESettings::Get();
    mTeamSpin = Get("TEAMSG", true)->AsSpinGroup();
    mNavBar = (cFENavBar*)cFEManager::Get()->FindScreen("NAVBAR");
    mNavBar->Attach(this);
    if (settings->mStamp == FE_STAMP_STANDINGS_FRANCHISE_STATIC)
        mNavBar->AddAccept(1);
    else
        mNavBar->AddBack(0);
    mNavBar->CloseGaps();
    if (settings->mStamp == FE_STAMP_STANDINGS_FRANCHISE) {
        mFranchiseGroup = Get("FRANCHISE", true)->AsGroup();
        mCell = mFranchiseGroup->Get("CELL", true)->AsGridGroup();
        Get("FRANSTATIC", true)->SetVisible(false);
        mTeamList = mFranchiseGroup->Get("TEAMNAMETL", true)->AsTextList();
    } else {
        mFranchiseGroup = Get("FRANSTATIC", true)->AsGroup();
        mCell = mFranchiseGroup->Get("CELL", true)->AsGridGroup();
        Get("FRANCHISE", true)->SetVisible(false);
        mTeamList = mFranchiseGroup->Get("TEAMNAMETL", true)->AsTextList();
        mTeamSpin->SetEnabled(false);
    }
    mFranchiseGroup->SetVisible(true);
    ((cFEFTopBar*)cFEManager::Get()->FindScreen("FTOPBAR"))
        ->SetVisible(cSeason::Get()->IsSpringTraining() == 0);
    ListDivisions();
    UpdateStandings();
}

// Leaves the screen, or turns between the two halves of a season.
void cFEStandings::OnNavBar(int command, int pad) {
    cFEScreenName name;
    switch (command) {
    case COMMAND_BACK:
        name = "BACK";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case COMMAND_ADVANCE:
        name = "ADVANCE";
        cFEManager::Get()->GoToScreen(name.mText, this);
        break;
    case COMMAND_HALF:
        FrontendAudio::Get()->Play(163);
        mIsFirstHalf ^= 1;
        UpdateStandings();
        break;
    }
}

// Another group of teams was chosen: lists its standings.
void cFEStandings::OnSpin(cFESpinGroup* spin, bool next) {
    if (spin == mTeamSpin)
        UpdateStandings();
}

// Nothing to do.
void cFEStandings::OnGridMove(cFEGridGroup* grid) {}

// Another league was chosen: shows its table from the first column on.
void cFEStandings::Unk230(int value, int value2) {
    mCell->SetColumn(mCell->GetFirstColumn());
    ListDivisions();
    UpdateStandings();
}

// Moves left in the table; the franchise's table that only shows (STANDINGS_FRANCHISE_STATIC) has
// nothing to select.
bool cFEStandings::OnLeft(int pad) {
    if (cFESettings::Get()->mStamp != FE_STAMP_STANDINGS_FRANCHISE_STATIC)
        mCell->OnLeft();
    return true;
}

// Left was let go: the table stops turning.
bool cFEStandings::OnLeftReleased(int pad) {
    if (cFESettings::Get()->mStamp != FE_STAMP_STANDINGS_FRANCHISE_STATIC)
        mCell->OnLeftReleased();
    return true;
}

// Moves right in the table.
bool cFEStandings::OnRight(int pad) {
    if (cFESettings::Get()->mStamp != FE_STAMP_STANDINGS_FRANCHISE_STATIC)
        mCell->OnRight();
    return true;
}

// Right was let go: the table stops turning.
bool cFEStandings::OnRightReleased(int pad) {
    if (cFESettings::Get()->mStamp != FE_STAMP_STANDINGS_FRANCHISE_STATIC)
        mCell->OnRightReleased();
    return true;
}

// Moves up in the table.
bool cFEStandings::OnUp(int pad) {
    if (cFESettings::Get()->mStamp != FE_STAMP_STANDINGS_FRANCHISE_STATIC)
        mCell->OnUp();
    return true;
}

// Up was let go: the table stops scrolling.
bool cFEStandings::OnUpReleased(int pad) {
    if (cFESettings::Get()->mStamp != FE_STAMP_STANDINGS_FRANCHISE_STATIC)
        mCell->OnUpReleased();
    return true;
}

// Moves down in the table.
bool cFEStandings::OnDown(int pad) {
    if (cFESettings::Get()->mStamp != FE_STAMP_STANDINGS_FRANCHISE_STATIC)
        mCell->OnDown();
    return true;
}

// Down was let go: the table stops scrolling.
bool cFEStandings::OnDownReleased(int pad) {
    if (cFESettings::Get()->mStamp != FE_STAMP_STANDINGS_FRANCHISE_STATIC)
        mCell->OnDownReleased();
    return true;
}

// Turns the group of teams back.
bool cFEStandings::OnPrevious(int pad) {
    mTeamSpin->OnPrevious(true);
    return true;
}

// Stops turning the group of teams back.
bool cFEStandings::OnPreviousReleased(int pad) {
    mTeamSpin->OnPreviousReleased();
    return true;
}

// Turns the group of teams on.
bool cFEStandings::OnNext(int pad) {
    mTeamSpin->OnNext(true);
    return true;
}

// Stops turning the group of teams on.
bool cFEStandings::OnNextReleased(int pad) {
    mTeamSpin->OnNextReleased();
    return true;
}

// Lists the divisions of a level that a franchise can turn through, with the one of the user's team
// chosen. Spring training has groups in their place, two in its first league and three in the
// second. In any other mode the list stays empty.
void cFEStandings::ListDivisions() {
    mTeamList->Clear();
    if (cSeason::Get()->IsSpringTraining() == 1) {
        mKind = KIND_SPRING_TRAINING;
        mTeamList->Add(16473, 0);
        mTeamList->Add(16473, 0);
        mTeamList->Add(16474, 1);
        mTeamList->Add(16474, 1);
        mTeamList->Add(16474, 1);
        unsigned int team = cFESettings::Get()->mData.GetUnk600Payload();
        unsigned int organization = lbl_8061930C->GetOrganization(team);
        int league = lbl_8061930C->ReadPayloadValueByKey(ORG_SPRING, organization);
        mTeamList->SelectValue(league);
        mCell->SetColumnCount(20, false);
    } else if (cFESettings::Get()->IsFranchise() == true) {
        mKind = KIND_FRANCHISE;
        int level = cFESettings::Get()->mData.mUnk600;
        int first = NUM_DIVISIONS;
        int last = NUM_DIVISIONS;
        GetLevelDivisions(level, &first, &last);
        for (eDivision division = (eDivision)first; division <= last; ++division)
            mTeamList->Add(GetDivisionText(division), division);
        unsigned int team = cFESettings::Get()->mData.GetUnk600Payload();
        int current = lbl_8061930C->ReadLookupIntByKey(TEAM_DIVISION, team);
        mTeamList->SelectValue(current);
        if (cFESettings::Get()->mStamp == FE_STAMP_STANDINGS_FRANCHISE_STATIC)
            mCell->SetColumnCount(8, false);
        else if (level == kTeamLevelMajor)
            mCell->SetColumnCount(20, false);
        else
            mCell->SetColumnCount(17, false);
    }
}

// Ranks the teams of a group of spring training by their wins.
void cFEStandings::FindSpringStandings(cDivisionStandings* standings, int group) {
    cDatabaseTableManager* database = lbl_8061930C;
    cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
    unsigned int sets[] = { TEAMS_UNK4000000, TEAMS_UNK4000000, TEAMS_UNK8000000, TEAMS_UNK8000000,
                            TEAMS_UNK8000000 };
    cTeamList<40> teams;
    ListTeams(&teams, sets[group]);
    SortTeamsByWins(&teams, true);
    for (int i = 0; i < sSpringTeamCounts[group]; i++) {
        cDivisionStanding standing;
        standing.mTeam = teams[sSpringFirstTeams[group] + i];
        standing.mGames = calendar->CountGames(standing.mTeam);
        standing.mWins = (int)database->ReadLookupPairFloatByKey(TEAM_RECORD_WINS, standing.mTeam,
                                                                 1);
        standing.mLosses = (int)database->ReadLookupPairFloatByKey(TEAM_RECORD_LOSSES,
                                                                   standing.mTeam, 1);
        standing.mPlayoffPlace = PLAYOFFS_NOT_IN;
        standing.mRace = RACE_OPEN;
        standing.mGamesBehind = 0.0f;
        standing.mRunsAllowed = database->GetTeamRunsAllowed(standing.mTeam);
        standing.mRuns = database->GetTeamRuns(standing.mTeam);
        standings->Append(standing);
    }
}

// Lists the teams of the division, group or half with their records, and once the day of the
// majors' all-star game is over the race for the wild card beside them. Outside a franchise
// (KIND_SEASON) the keys of the teams are never filled in, though the streak and the averages are
// looked up by them.
void cFEStandings::UpdateStandings() {
    cDatabaseTableManager* database = lbl_8061930C;
    int division = mTeamList->GetValue();
    int level = GetDivisionLevel(division);
    cFEGroup* half = mFranchiseGroup->Get("DISPLAYHALF", true)->AsGroup();
    half->SetVisible(false);
    if (mKind != KIND_SPRING_TRAINING) {
        if (HasDivisionHalves(division) == 1 && IsSecondHalf(level) == 1) {
            half->SetVisible(true);
            if (mIsFirstHalf == 1) {
                half->Get("FIRSTHALF", true)->SetVisible(true);
                half->Get("SECONDHALF", true)->SetVisible(false);
            } else {
                half->Get("FIRSTHALF", true)->SetVisible(false);
                half->Get("SECONDHALF", true)->SetVisible(true);
            }
            mNavBar->Add(2, 6672, COMMAND_HALF);
        } else {
            mIsFirstHalf = 0;
            mNavBar->Remove(2);
        }
    }
    switch (level) {
    case kTeamLevelMajor:
        mStatSet = STATS_THIS_YEAR;
        break;
    case kTeamLevelAAA:
        mStatSet = STATS_AAA;
        break;
    case kTeamLevelAA:
        mStatSet = STATS_AA;
        break;
    case kTeamLevelA:
        mStatSet = STATS_A;
        break;
    }
    cDivisionStandings* standings = 0;
    cDivisionStanding storage[6];
    cDivisionStandings springStandings(storage, 6);
    if (mKind != KIND_SPRING_TRAINING) {
        standings = &GetDivisionStandings(division, mIsFirstHalf);
        GetWildCardStandings(division); // nothing uses the answer
    } else {
        standings = &springStandings;
        FindSpringStandings(standings, mTeamList->GetIndex());
    }
    unsigned int teams[MAX_TEAMS];
    unsigned short names[MAX_TEAMS][32];
    char numbers[MAX_TEAMS][8];
    unsigned short wideNumbers[MAX_TEAMS][8];
    const char* numberTexts[MAX_TEAMS];
    const unsigned short* texts[MAX_TEAMS];
    const unsigned short* title[1];
    int count = standings->GetCount();
    int row = count >= mCell->GetRow() ? mCell->GetRow() : count;
    int column = mCell->GetColumn();
    cSeasonCalendar* calendar = cSeason::Get()->mCalendar;
    int i = 0;
    float value = 0.0f;
    cTeamRecords records[MAX_TEAMS];
    mCell->SetHighlighted(false);
    mCell->SetRowCount(count + 1, false);
    mCell->Init();
    int shown;
    if (mKind != KIND_SEASON) {
        unsigned int organization = database->GetLabelRowWord(0);
        int selected = -1;
        unsigned int team = database->ReadPayloadIntByKey(GetLevelTeamField(level), organization);
        for (i = 0; i < count; i++) {
            teams[i] = (*standings)[i].mTeam;
            if (teams[i] == team)
                selected = i + 1;
        }
        if (selected != -1)
            mCell->SetRowSelected(selected, true);
        int isClinched = 0;
        for (i = 0; i < count; i++) {
            if (cSeason::Get()->IsSpringTraining() == 1) {
                unsigned short format[16];
                USTR_frombytes(format, (const unsigned char*)"%d");
                USTR_sprintf(wideNumbers[i], format,
                             sSpringFirstTeams[mTeamList->GetIndex()] + i + 1);
                texts[i] = wideNumbers[i];
            } else {
                int place = (*standings)[i].mPlayoffPlace;
                if (place == PLAYOFFS_NOT_IN && !standings->IsCounted(i))
                    place = PLAYOFFS_PLACE_OPEN;
                switch (place) {
                case PLAYOFFS_NOT_IN:
                    texts[i] = lbl_8061977C->GetText(3004);
                    break;
                case PLAYOFFS_DIVISION_WINNER:
                    isClinched = 1;
                    texts[i] = lbl_8061977C->GetText(8120);
                    break;
                case PLAYOFFS_WILD_CARD:
                    isClinched = 1;
                    texts[i] = lbl_8061977C->GetText(8121);
                    break;
                case PLAYOFFS_DIVISION_WILD_CARD:
                case PLAYOFFS_PLACE_OPEN:
                    isClinched = 1;
                    texts[i] = lbl_8061977C->GetText(8122);
                    break;
                default:
                    texts[i] = lbl_8061977C->GetText(3004);
                    break;
                }
            }
        }
        mCell->SetColumnTexts(0, texts, FEELEMENT_TEXT, 1, count);
        if (isClinched == 1)
            mFranchiseGroup->Get("CLINCHED", true)->SetVisible(true);
        else
            mFranchiseGroup->Get("CLINCHED", true)->SetVisible(false);
        title[0] = lbl_8061977C->GetText(3311);
        mCell->SetColumnTexts(1, title, FEELEMENT_TEXT, 0, 0);
        for (i = 0; i < count; i++) {
            database->ReadLookupWideTextByKey(TEAMTEXT_NAME, teams[i], names[i]);
            texts[i] = names[i];
        }
        mCell->SetColumnTexts(1, texts, FEELEMENT_TEXT, 1, count);
    }
    mFirstColumn = mKind != KIND_SEASON ? -1 : 0;
    shown = mFirstColumn + 3;
    title[0] = lbl_8061977C->GetText(6500);
    mCell->SetColumnTexts(shown, title, FEELEMENT_TEXT, 0, 0);
    for (i = 0; i < count; i++) {
        int wins = (*standings)[i].mWins;
        sprintf(numbers[i], "%d", wins);
        numberTexts[i] = numbers[i];
    }
    mCell->SetColumnTexts(shown, numberTexts, FEELEMENT_TEXT, 1, count);
    shown = mFirstColumn + 4;
    title[0] = lbl_8061977C->GetText(6501);
    mCell->SetColumnTexts(shown, title, FEELEMENT_TEXT, 0, 0);
    for (i = 0; i < count; i++) {
        int losses = (*standings)[i].mLosses;
        sprintf(numbers[i], "%d", losses);
        numberTexts[i] = numbers[i];
    }
    mCell->SetColumnTexts(shown, numberTexts, FEELEMENT_TEXT, 1, count);
    shown = mFirstColumn + 5;
    title[0] = lbl_8061977C->GetText(6502);
    mCell->SetColumnTexts(shown, title, FEELEMENT_TEXT, 0, 0);
    for (i = 0; i < count; i++) {
        float wins = (*standings)[i].mWins;
        float losses = (*standings)[i].mLosses;
        float games = wins + losses;
        float share = games > 0.0f ? wins / games : 0.0f;
        sprintf(numbers[i], "%.3f", share);
        numberTexts[i] = DropLeadingZero(numbers[i]);
    }
    mCell->SetColumnTexts(shown, numberTexts, FEELEMENT_TEXT, 1, count);
    shown = mFirstColumn + 6;
    title[0] = lbl_8061977C->GetText(6511);
    mCell->SetColumnTexts(shown, title, FEELEMENT_TEXT, 0, 0);
    for (i = 0; i < count; i++) {
        if (mKind != KIND_SPRING_TRAINING) {
            float behind = (*standings)[i].mGamesBehind;
            // EA's slip: the dash for a team that is not behind is written over right away.
            if (behind <= 0.0f)
                USTR_strcpyW(numbers[i], lbl_8061977C->GetText(15312));
            sprintf(numbers[i], "%.1f", behind);
        } else {
            USTR_strcpyW(numbers[i], lbl_8061977C->GetText(15312));
        }
        numberTexts[i] = numbers[i];
    }
    mCell->SetColumnTexts(shown, numberTexts, FEELEMENT_TEXT, 1, count);
    shown = mFirstColumn + 7;
    title[0] = lbl_8061977C->GetText(6503);
    mCell->SetColumnTexts(shown, title, FEELEMENT_TEXT, 0, 0);
    for (i = 0; i < count; i++) {
        value = database->GetStreak(teams[i]);
        if (value < 0.0f)
            USTR_sprintf(wideNumbers[i], lbl_8061977C->GetText(15311), (int)-value);
        else if (value > 0.0f)
            USTR_sprintf(wideNumbers[i], lbl_8061977C->GetText(15310), (int)value);
        else
            USTR_strcpy(wideNumbers[i], lbl_8061977C->GetText(15312));
        texts[i] = wideNumbers[i];
    }
    mCell->SetColumnTexts(shown, texts, FEELEMENT_TEXT, 1, count);
    shown = mFirstColumn + 8;
    title[0] = lbl_8061977C->GetText(6504);
    mCell->SetColumnTexts(shown, title, FEELEMENT_TEXT, 0, 0);
    for (i = 0; i < count; i++) {
        sprintf(numbers[i], "%d", (*standings)[i].mRuns);
        numberTexts[i] = numbers[i];
    }
    mCell->SetColumnTexts(shown, numberTexts, FEELEMENT_TEXT, 1, count);
    if (cFESettings::Get()->mStamp != FE_STAMP_STANDINGS_FRANCHISE_STATIC) {
        shown = mFirstColumn + 9;
        title[0] = lbl_8061977C->GetText(6505);
        mCell->SetColumnTexts(shown, title, FEELEMENT_TEXT, 0, 0);
        for (i = 0; i < count; i++) {
            sprintf(numbers[i], "%d", (*standings)[i].mRunsAllowed);
            numberTexts[i] = numbers[i];
        }
        mCell->SetColumnTexts(shown, numberTexts, FEELEMENT_TEXT, 1, count);
        if (mKind == KIND_SEASON) {
            mFirstColumn = -6;
        } else {
            int game = calendar->FindGame(0, kSearchForward, kGameNotPlayed, level, 0,
                                          kOpponentAny, NUM_TEAM_SIDES, 0, kNoDivision);
            unsigned int gameCount = database->CountGames(level);
            if (game == kNoGame || game >= gameCount)
                game = gameCount;
            for (i = 0; i < count; i++)
                GetTeamRecords(teams[i], game, &records[i]);
            shown = mFirstColumn + 10;
            title[0] = lbl_8061977C->GetText(6512);
            mCell->SetColumnTexts(shown, title, FEELEMENT_TEXT, 0, 0);
            for (i = 0; i < count; i++) {
                int wins = records[i].mLastTen.mWins;
                int losses = records[i].mLastTen.mLosses;
                sprintf(numbers[i], "%d-%d", wins, losses);
                numberTexts[i] = numbers[i];
            }
            mCell->SetColumnTexts(shown, numberTexts, FEELEMENT_TEXT, 1, count);
            shown = mFirstColumn + 11;
            title[0] = lbl_8061977C->GetText(6513);
            mCell->SetColumnTexts(shown, title, FEELEMENT_TEXT, 0, 0);
            for (i = 0; i < count; i++) {
                int wins = records[i].mHome.mWins;
                int losses = records[i].mHome.mLosses;
                sprintf(numbers[i], "%d-%d", wins, losses);
                numberTexts[i] = numbers[i];
            }
            mCell->SetColumnTexts(shown, numberTexts, FEELEMENT_TEXT, 1, count);
            shown = mFirstColumn + 12;
            title[0] = lbl_8061977C->GetText(6514);
            mCell->SetColumnTexts(shown, title, FEELEMENT_TEXT, 0, 0);
            for (i = 0; i < count; i++) {
                int wins = records[i].mRoad.mWins;
                int losses = records[i].mRoad.mLosses;
                sprintf(numbers[i], "%d-%d", wins, losses);
                numberTexts[i] = numbers[i];
            }
            mCell->SetColumnTexts(shown, numberTexts, FEELEMENT_TEXT, 1, count);
            if (level != kTeamLevelMajor) {
                mFirstColumn -= 3;
            } else {
                shown = mFirstColumn + 13;
                title[0] = lbl_8061977C->GetText(6515);
                mCell->SetColumnTexts(shown, title, FEELEMENT_TEXT, 0, 0);
                for (i = 0; i < count; i++) {
                    int wins = records[i].mDivisions[0].mWins;
                    int losses = records[i].mDivisions[0].mLosses;
                    sprintf(numbers[i], "%d-%d", wins, losses);
                    numberTexts[i] = numbers[i];
                }
                mCell->SetColumnTexts(shown, numberTexts, FEELEMENT_TEXT, 1, count);
                shown = mFirstColumn + 14;
                title[0] = lbl_8061977C->GetText(6516);
                mCell->SetColumnTexts(shown, title, FEELEMENT_TEXT, 0, 0);
                for (i = 0; i < count; i++) {
                    int wins = records[i].mDivisions[1].mWins;
                    int losses = records[i].mDivisions[1].mLosses;
                    sprintf(numbers[i], "%d-%d", wins, losses);
                    numberTexts[i] = numbers[i];
                }
                mCell->SetColumnTexts(shown, numberTexts, FEELEMENT_TEXT, 1, count);
                shown = mFirstColumn + 15;
                title[0] = lbl_8061977C->GetText(6517);
                mCell->SetColumnTexts(shown, title, FEELEMENT_TEXT, 0, 0);
                for (i = 0; i < count; i++) {
                    int wins = records[i].mDivisions[2].mWins;
                    int losses = records[i].mDivisions[2].mLosses;
                    sprintf(numbers[i], "%d-%d", wins, losses);
                    numberTexts[i] = numbers[i];
                }
                mCell->SetColumnTexts(shown, numberTexts, FEELEMENT_TEXT, 1, count);
            }
        }
        shown = mFirstColumn + 16;
        title[0] = lbl_8061977C->GetText(6506);
        mCell->SetColumnTexts(shown, title, FEELEMENT_TEXT, 0, 0);
        for (i = 0; i < count; i++) {
            value = database->GetTeamBattingAverage(teams[i], mStatSet);
            sprintf(numbers[i], "%.3f", value);
            numberTexts[i] = DropLeadingZero(numbers[i]);
        }
        mCell->SetColumnTexts(shown, numberTexts, FEELEMENT_TEXT, 1, count);
        shown = mFirstColumn + 17;
        title[0] = lbl_8061977C->GetText(6507);
        mCell->SetColumnTexts(shown, title, FEELEMENT_TEXT, 0, 0);
        for (i = 0; i < count; i++) {
            sprintf(numbers[i], "%d", database->GetTeamHomeRuns(teams[i], mStatSet));
            numberTexts[i] = numbers[i];
        }
        mCell->SetColumnTexts(shown, numberTexts, FEELEMENT_TEXT, 1, count);
        shown = mFirstColumn + 18;
        title[0] = lbl_8061977C->GetText(6508);
        mCell->SetColumnTexts(shown, title, FEELEMENT_TEXT, 0, 0);
        for (i = 0; i < count; i++) {
            sprintf(numbers[i], "%d", database->GetTeamSteals(teams[i], mStatSet));
            numberTexts[i] = numbers[i];
        }
        mCell->SetColumnTexts(shown, numberTexts, FEELEMENT_TEXT, 1, count);
        shown = mFirstColumn + 19;
        title[0] = lbl_8061977C->GetText(6509);
        mCell->SetColumnTexts(shown, title, FEELEMENT_TEXT, 0, 0);
        for (i = 0; i < count; i++) {
            sprintf(numbers[i], "%.2f", database->GetTeamEarnedRunAverage(teams[i], mStatSet));
            numberTexts[i] = numbers[i];
        }
        mCell->SetColumnTexts(shown, numberTexts, FEELEMENT_TEXT, 1, count);
        shown = mFirstColumn + 20;
        title[0] = lbl_8061977C->GetText(6510);
        mCell->SetColumnTexts(shown, title, FEELEMENT_TEXT, 0, 0);
        for (i = 0; i < count; i++) {
            value = database->GetTeamFieldingAverage(teams[i], mStatSet);
            sprintf(numbers[i], "%.3f", value);
            numberTexts[i] = DropLeadingZero(numbers[i]);
        }
        mCell->SetColumnTexts(shown, numberTexts, FEELEMENT_TEXT, 1, count);
    }
    mCell->SetHighlighted(true);
    if (row > 0)
        mCell->SetSelection(row, column);
    int allStarGame = calendar->FindAllStarGame(kTeamLevelMajor);
    if (allStarGame != kNoGame
        && database->GetGameDay(allStarGame, kTeamLevelMajor) < cSeason::Get()->mDay) {
        int raceCount = 0;
        cFEGridGroup* grid =
            mFranchiseGroup->Get("WILDCARDRACE", true)
                ->AsGroup()
                ->Get("WILDCARDRACE", true)
                ->AsGridGroup();
        cWildCardStandings* race = GetWildCardRace(GetDivisionLeague(mTeamList->GetValue()));
        if (race)
            raceCount = race->GetCount();
        grid->SetRowCount(raceCount, false);
        grid->Init();
        if (raceCount > 0) {
            for (i = 0; i < raceCount; i++) {
                unsigned short name[100];
                char number[32];
                database->ReadLookupWideTextByKey(TEAMTEXT_NAME, (*race)[i].mTeam, name);
                grid->SetCellText(i, 0, name, FEELEMENT_TEXT);
                sprintf(number, "%.1f", (*race)[i].mGamesBehind);
                grid->SetCellText(i, 1, number, FEELEMENT_TEXT);
            }
            mFranchiseGroup->Get("WILDCARDRACE", true)->SetVisible(true);
            grid->SetHighlighted(true);
        } else {
            mFranchiseGroup->Get("WILDCARDRACE", true)->SetVisible(false);
        }
    } else {
        mFranchiseGroup->Get("WILDCARDRACE", true)->SetVisible(false);
    }
    Get("FRANSTATIC", true)->AsGroup()->Get("CELL", true)->SetHighlighted(false);
}
