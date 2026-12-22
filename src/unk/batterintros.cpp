// How the announcer introduces a batter: with something that they have done in this game, each fact once if
// possible. The file's name is ours.
#include "unk/commentary.h"

#include <stdlib.h>

#include "common/ai/player/player.h"
#include "unk/speechevents.h"
#include "unk/speechstate.h"

// Nobody has been introduced yet.
BatterIntros::BatterIntros()
{
    mCapacity = MAX_BATTERS;
    Reset();
}

// Forgets every batter and what was said about them.
void BatterIntros::Reset()
{
    for (int i = 0; i < mCapacity; i++) {
        mBatters[i].mName = -1;
        for (int j = 0; j < NUM_FACTS; j++) {
            mBatters[i].mSaid[j] = 0;
        }
    }
    mBatter = -1;
    mFact = FACT_NONE;
    mSecondFact = FACT_NONE;
}

// The introduction has been said: the facts in it are used up.
void BatterIntros::MarkSaid()
{
    if (mBatter != -1 && mFact != FACT_NONE) {
        mBatters[mBatter].mSaid[mFact] = 1;
        if (mSecondFact != FACT_NONE) {
            mBatters[mBatter].mSaid[mSecondFact] = 1;
        }
    }
}

// Introduces the batter who is up. When the fact picked is the hits, and there were at least two times at bat,
// the hits and times at bat are told. Otherwise the fact picked may be, from the second third of the game on, 39
// times in 100. In the other cases the batter is introduced without one. The last lines, about the hits once
// more, are never said: whatever brings a fact also counts as done.
void BatterIntros::Say(PlayState* play)
{
    int index;
    int name = play->GetBatterName();
    for (index = 0; index < mCapacity; index++) {
        if (mBatters[index].mName == -1 || mBatters[index].mName == name) {
            break;
        }
    }
    int third = play->GetGameThirdMask();
    mBatter = -1;
    mSecondFact = FACT_NONE;
    mFact = FACT_NONE;
    if (index < mCapacity) {
        bool hasFact = true;
        bool isDone = false;
        mBatters[index].mName = name;
        int fact = PickFact(index, play);
        int atBats = (int)play->mBatter->Unk80253F54(BATTING_AT_BATS, ALL_STAT_SPLITS, STATS_THIS_GAME);
        if (fact == FACT_HITS && atBats > 1) {
            isDone = true;
            int hitsMask = play->GetHitsMask();
            int atBatsMask = play->GetAtBatsMask();
            int batter = play->GetBatterName();
            Speech_batter_intro_w_hits_atbats(hitsMask, atBatsMask, batter, play->GetBatterHasNameMask());
            mBatter = index;
            mFact = FACT_HITS;
            fact = PickFact(index, play);
        } else if (fact != FACT_NONE && third > 1 && rand() % 100 > 60) {
            int value;
            int hits = 0;
            int mask = GetFact(fact, &value, play);
            if (mask == 1) {
                hits = value;
            }
            int number = value;
            int batter = play->GetBatterName();
            isDone = true;
            Speech_batter_intro_w_solo_stat(number, mask, batter, play->GetBatterHasNameMask(), hits);
            mBatter = index;
            mFact = fact;
        } else {
            hasFact = false;
            int hasName = play->GetHasNameMask(play->mBatter);
            int batter = play->GetBatterName();
            int intro = play->GetBatterIntroMask();
            int inning = play->GetInningBit();
            Speech_batter_intro(hasName, batter, intro, inning, play->GetInningStateMask());
        }
        if (hasFact && !isDone) {
            int hits = play->GetBatterHits();
            if (fact == FACT_HITS && hits > 0) {
                if (rand() % 100 > 50) {
                    Speech_batter_hits_in_game(play->GetBatterName(), hits);
                } else {
                    int hitsMask = play->GetHitsMask();
                    Speech_batter_hits_and_at_bats(hitsMask, play->GetAtBatsMask());
                }
                mBatter = index;
                mSecondFact = fact;
                rand();
            }
        }
    }
}

// Picks one of the facts that there is something to tell about and that were not used for the batter yet, or
// FACT_NONE.
int BatterIntros::PickFact(int batter, PlayState* play)
{
    int facts[NUM_FACTS + 1];
    int count = 0;
    int result = FACT_NONE;
    for (int i = 0; i < NUM_FACTS; i++) {
        int value;
        if (!mBatters[batter].mSaid[i] && GetFact(i, &value, play) && value > 0) {
            facts[count++] = i;
        }
    }
    if (count > 0) {
        result = facts[rand() % count];
    }
    return result;
}

// Reads a fact, and gives the bit that the lines know it by. The value is -1 for a fact that only repeats the
// home runs. For the runs that were scored, the number of home runs is told.
int BatterIntros::GetFact(int fact, int* value, PlayState* play)
{
    int mask = 0;
    switch (fact) {
    case FACT_STEALS:
        mask = 2;
        *value = play->GetBatterSteals();
        break;
    case FACT_HITS: {
        int hits = play->GetBatterHits();
        if (hits != play->GetBatterHomeRuns()) {
            *value = hits;
            mask = 1;
        } else {
            *value = -1;
        }
        break;
    }
    case FACT_SINGLES:
        mask = 0x10000;
        *value = play->GetBatterSingles();
        break;
    case FACT_DOUBLES:
        mask = 4;
        *value = play->GetBatterDoubles();
        break;
    case FACT_TRIPLES:
        mask = 8;
        *value = play->GetBatterTriples();
        break;
    case FACT_RUNS: {
        int runs = play->GetBatterRuns();
        int homeRuns = play->GetBatterHomeRuns();
        if (runs != homeRuns) {
            *value = homeRuns;
            mask = 0x20;
        } else {
            *value = -1;
        }
        break;
    }
    case FACT_HOME_RUNS:
        mask = 0x20;
        *value = play->GetBatterHomeRuns();
        break;
    case FACT_RUNS_BATTED_IN: {
        int runs = play->GetBatterRunsBattedIn();
        if (runs != play->GetBatterHomeRuns()) {
            *value = runs;
            mask = 0x40;
        } else {
            *value = -1;
        }
        break;
    }
    case FACT_WALKS:
        mask = 0x80;
        *value = play->GetBatterWalks();
        break;
    case NUM_FACTS:
    case FACT_NONE:
        *value = -1;
        break;
    }
    return mask;
}
