// fetransitionconditions.cpp: the conditions a front end transition checks. A state goes to the
// target of the first of its transitions whose conditions all hold for the control that was used.
#include "common/frontend/fetransitionconditions.h"

#include "common/assetmanager/resource_model_banks.h"
#include "common/animation/animationmarkers.h"
#include "common/render/stadiumrender.h"
#include "gamelib/animlib/animgraph.h"
#include "common/frontend/febeastmomentumlogic.h"
#include "common/database/databasetablemanager.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/season.h"
#include "common/database/teamrecords.h"
#include "common/frontend/fechoices.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/festatemachine.h"

#include <string.h>

static const char* sConditionEnabled = "1";
static const char* sConditionSeparator = ",";

// Reads the "1," or "0," in front of a condition's text.
bool cFECondition::ParseEnabled(const char*& text, int size)
{
    unsigned int copied = 0;
    if (strlen(text) != 0) {
        char enabled[4];
        CopyTextToSeparator(text, size, enabled, sizeof(enabled), sConditionSeparator, 1, &copied);
        if (copied + 1 < size)
            text += copied + 1;
        else
            text += copied;
        if (strcmp(sConditionEnabled, enabled) == 0)
            return true;
    }
    return false;
}

#define FE_SKUS(CHOICE)       \
    CHOICE(PC, 1 << 0)        \
    CHOICE(CONSOLES, 1 << 1)  \
    CHOICE(XBOX, 1 << 2)      \
    CHOICE(PS2, 1 << 3)       \
    CHOICE(GC, 1 << 4)

static const char* sSKUChoices = FE_SKUS(FE_CHOICE_TEXT);
static const char* sSKUNames[] = { FE_SKUS(FE_CHOICE_NAME) };
static const int sSKUs[] = { FE_SKUS(FE_CHOICE_VALUE) };

// Set when at least one machine is ticked.
bool cFEExcludeSKUList::IsSet() const
{
    if (mSKUs == 0)
        return false;
    return true;
}

// This is the GameCube game, so the console and GC choices are the ones that rule it out.
bool cFEExcludeSKUList::Check(const cFEScreenName&)
{
    if (!IsSet())
        return true;
    if (mSKUs & (1 << 1))
        return false;
    if (mSKUs & (1 << 4))
        return false;
    return true;
}

// Any number of machines, separated by commas.
void cFEExcludeSKUList::Parse(const char* text, int size)
{
    unsigned int copied = 0;
    if (strlen(text) != 0) {
        do {
            char name[20];
            CopyTextToSeparator(text, size, name, sizeof(name), sConditionSeparator, 1, &copied);
            size -= copied + 1;
            if (size > 0)
                text += copied + 1;
            else
                text += copied;
            for (int sku = 0; sku < FE_NUM_ELEMENTS(sSKUNames); ++sku) {
                if (strcmp(name, sSKUNames[sku]) == 0) {
                    mSKUs |= sSKUs[sku];
                    break;
                }
            }
        } while (size > 0);
    } else {
        mSKUs = 0;
    }
}

// A list of check boxes.
void cFEExcludeSKUList::Register(cTunables* record)
{
    record->AddParsable("checkboxlist", "ExcludeSKUList", this, sSKUChoices);
}

// An empty name accepts every control.
bool cFEControlName::IsSet() const
{
    return strlen(mName.mText) != 0;
}

// The control used must be the one named.
bool cFEControlName::Check(const cFEScreenName& control)
{
    if (!IsSet())
        return true;
    return strcmp(control.mText, mName.mText) == 0;
}

// The switch, then the name of the control.
void cFEControlName::Parse(const char* text, int size)
{
    if (strlen(text) != 0) {
        const char* name = text;
        if (ParseEnabled(name, size))
            strcpy(mName.mText, name);
        else
            mName.mText[0] = 0;
    }
}

// A check box with a text field, ticked to begin with.
void cFEControlName::Register(cTunables* record)
{
    record->AddParsable("checkboxenablededit", "ControlName", this, "1,Name");
}

// No file means the way in does not matter.
bool cFEPreviousFlow::IsSet() const
{
    return mFile != 0;
}

// Not used: the check with a target state replaces it.
bool cFEPreviousFlow::Check(const cFEScreenName&)
{
    return false;
}

// target is the state the transition leads to.
bool cFEPreviousFlow::Check(const cFEScreenName&, unsigned int target)
{
    if (!IsSet())
        return true;
    return cFEStateMachine::Get()->CameFrom(mFile, target);
}

// The switch, then the name of the screen file.
void cFEPreviousFlow::Parse(const char* text, int size)
{
    if (strlen(text) != 0) {
        const char* name = text;
        if (ParseEnabled(name, size))
            mFile = HashString(name, 0);
        else
            mFile = 0;
    }
}

// A check box with a text field.
void cFEPreviousFlow::Register(cTunables* record)
{
    record->AddParsable("checkboxenablededit", "PreviousFlow", this, "0,Name");
}

static const char* sRoundChoices = "0#Round#REGULAR_SEASON, COMPLETE";
static const char* sRoundNames[] = {
    "REGULAR_SEASON", "QUARTER_FINALS", "SEMI_FINALS", "FINALS", "COMPLETE"
};
static const int sRounds[] = { -1, 0, 1, 2, 3 };

// -999 accepts any round.
bool cFERoundIs::IsSet() const
{
    if (mRound == -999)
        return false;
    return true;
}

// Compares with the round of the series the front end is showing.
bool cFERoundIs::Check(const cFEScreenName&)
{
    if (!IsSet())
        return true;
    return mRound == GetPlayoffRound(cFESettings::Get()->mData.mTeamLevel);
}

// The switch, then the name of a round.
void cFERoundIs::Parse(const char* text, int size)
{
    if (strlen(text) != 0) {
        const char* choice = text;
        int round = 0;
        if (ParseEnabled(choice, size)) {
            for (; round < FE_NUM_ELEMENTS(sRoundNames); ++round) {
                if (strcmp(choice, sRoundNames[round]) == 0) {
                    mRound = sRounds[round];
                    break;
                }
            }
        } else {
            mRound = -999;
        }
    }
}

// A check box with the list of rounds.
void cFERoundIs::Register(cTunables* record)
{
    record->AddParsable("checkboxenabledcombo", "RoundIs", this, sRoundChoices);
}

// -999 rules out no round.
bool cFERoundIsNot::IsSet() const
{
    if (mRound == -999)
        return false;
    return true;
}

// The opposite of cFERoundIs.
bool cFERoundIsNot::Check(const cFEScreenName&)
{
    if (!IsSet())
        return true;
    bool holds = true;
    if (mRound == GetPlayoffRound(cFESettings::Get()->mData.mTeamLevel))
        holds = false;
    return holds;
}

// The switch, then the name of a round.
void cFERoundIsNot::Parse(const char* text, int size)
{
    if (strlen(text) != 0) {
        const char* choice = text;
        int round = 0;
        if (ParseEnabled(choice, size)) {
            for (; round < FE_NUM_ELEMENTS(sRoundNames); ++round) {
                if (strcmp(choice, sRoundNames[round]) == 0) {
                    mRound = sRounds[round];
                    break;
                }
            }
        } else {
            mRound = -999;
        }
    }
}

// A check box with the list of rounds.
void cFERoundIsNot::Register(cTunables* record)
{
    record->AddParsable("checkboxenabledcombo", "RoundIsNot", this, sRoundChoices);
}

#define FE_CHECKS(CHOICE)                 \
    CHOICE(ISLASTDAYOFMONTH, 1 << 0)      \
    CHOICE(ALLGAMESPLAYED, 1 << 1)        \
    CHOICE(ISDEMO, 1 << 2)                \
    CHOICE(ISDEMOMOVIE, 1 << 3)           \
    CHOICE(ISDEMOGAME, 1 << 4)            \
    CHOICE(ISNOTSPRINGTRAINING, 1 << 5)   \
    CHOICE(NOPOINTSAWARDED, 1 << 6)

static const char* sCheckChoices = FE_CHECKS(FE_CHOICE_TEXT);
static const char* sCheckNames[] = { FE_CHECKS(FE_CHOICE_NAME) };
static const int sChecks[] = { FE_CHECKS(FE_CHOICE_VALUE) };

// Set when at least one question is ticked.
bool cFECheckList::IsSet() const
{
    if (mChecks == 0)
        return false;
    return true;
}

// The two questions about demos have fixed answers in the retail game.
static inline bool IsDemoMovie()
{
    return false;
}

static inline bool IsDemoGame()
{
    return true;
}

// Every chosen check must hold. ISDEMOMOVIE never does, and ISDEMOGAME always does.
bool cFECheckList::Check(const cFEScreenName&)
{
    if (IsSet()) {
        // The front end is showing the last day of a month, and the day's last game was played.
        if (((mChecks & (1 << 0)) && !cSeason::Get()->IsLastDayOfMonth(cFESettings::Get()->mData.GetDay()))
            || ((mChecks & (1 << 1))
                && !gDatabase->IsGamePlayed(gDatabase->CountGames(kTeamLevelMajor) - 1, kTeamLevelMajor)))
            return false;
        if ((mChecks & (1 << 2)) && !gGameStore->mGames[0]->mSettings->mIsDemo)
            return false;
        if ((mChecks & (1 << 3)) && !IsDemoMovie())
            return false;
        if ((mChecks & (1 << 4)) && !IsDemoGame())
            return false;
        if (mChecks & (1 << 5))
            return !cSeason::Get()->IsSpringTraining();
        if (mChecks & (1 << 6)) {
            cSeason* season = cSeason::Get();
            for (int profile = 0; profile < cSeasonPoints::NUM_PROFILES; ++profile) {
                if (season->GetPoints()->mProfiles[profile].mTotal * (season->GetPoints()->mProfiles[profile].mDifficulty + 1))
                    return false;
            }
        }
    }
    return true;
}

// Any number of checks, separated by commas.
void cFECheckList::Parse(const char* text, int size)
{
    unsigned int copied = 0;
    if (strlen(text) != 0) {
        do {
            char name[20];
            CopyTextToSeparator(text, size, name, sizeof(name), sConditionSeparator, 1, &copied);
            size -= copied + 1;
            if (size > 0)
                text += copied + 1;
            else
                text += copied;
            for (int check = 0; check < FE_NUM_ELEMENTS(sCheckNames); ++check) {
                if (strcmp(name, sCheckNames[check]) == 0) {
                    mChecks |= sChecks[check];
                    break;
                }
            }
        } while (size > 0);
    } else {
        mChecks = 0;
    }
}

// A list of check boxes.
void cFECheckList::Register(cTunables* record)
{
    record->AddParsable("checkboxlist", "CheckList", this, sCheckChoices);
}
