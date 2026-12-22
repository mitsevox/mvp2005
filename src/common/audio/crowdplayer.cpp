// Turns what happens in a baseball game into the sounds that the crowd makes. The crowd database has a
// reaction for each kind of play, by the side at bat and the state of the game. The file's name is
// ours.
#include "common/audio/crowd.h"

#include <stdlib.h>

// The crowd's part in one mode of the audio.
CrowdPlayer::CrowdPlayer(int mode)
{
    mMode = mode;
    mFlightTicks = 0;
}

// Nothing to let go of.
CrowdPlayer::~CrowdPlayer()
{
}

// Rolls for the reaction's first sound, and for the second one if the first stays out or both belong
// together.
void CrowdPlayer::Play(const CrowdReaction* reaction)
{
    bool played = false;
    int combine = reaction->GetCombine();
    int strength = reaction->GetStrength();
    int kind = reaction->GetKind();
    if ((unsigned int)rand() % 100 < reaction->GetChance()) {
        played = true;
        CrowdSounds::React(kind, strength, mFlightTicks);
    }
    if (!played || combine == CROWD_COMBINE_AND) {
        if ((unsigned int)rand() % 100 < reaction->GetOtherChance()) {
            CrowdSounds::React(reaction->GetOtherKind(), reaction->GetOtherStrength(), mFlightTicks);
        }
    }
}

// The crowd of a baseball game starts with no sound going on.
BaseballCrowd::BaseballCrowd() : CrowdPlayer(AUDIOMODE_BASEBALL)
{
    mExcitedSlot = -1;
    mAngrySlot = -1;
}

// Stops the sounds that go on.
BaseballCrowd::~BaseballCrowd()
{
    StopWaiting();
}

// The batter walks.
void BaseballCrowd::PlayWalk(unsigned int side, unsigned int runners, int situation)
{
    if (side <= 1 && runners <= 3 && situation >= 0 && situation <= 3 && situation >= 0) {
        Play(&CrowdSounds::Get()->mWalk.mReactions[side][runners][situation]);
    }
}

// The umpire calls a ball.
void BaseballCrowd::PlayBall(unsigned int side, unsigned int balls, unsigned int strikes, int situation)
{
    if (side <= 1 && balls != 0 && balls <= 3 && strikes <= 2 && situation <= 3 && situation >= 0) {
        Play(&CrowdSounds::Get()->mBall.mReactions[side][balls][strikes][situation]);
    }
}

// The batter lets a strike go by.
void BaseballCrowd::PlayLookingStrike(unsigned int side, unsigned int balls, unsigned int strikes,
                                      int situation)
{
    if (side <= 1 && balls <= 3 && strikes != 0 && strikes <= 2 && situation <= 3 && situation >= 0) {
        Play(&CrowdSounds::Get()->mLookingStrike.mReactions[side][balls][strikes][situation]);
    }
}

// The batter is out without a swing at the last strike.
void BaseballCrowd::PlayLookingStrikeout(unsigned int side, unsigned int outs, int gameState,
                                         int situation)
{
    if (side <= 1 && outs != 0 && outs <= 3 && gameState >= 0 && gameState <= 9 && situation <= 3
        && situation >= 0) {
        Play(&CrowdSounds::Get()->mLookingStrikeout.mReactions[side][outs][gameState][situation]);
    }
}

// The batter swings and misses.
void BaseballCrowd::PlaySwingingStrike(unsigned int side, unsigned int balls, unsigned int strikes,
                                       int situation)
{
    if (side <= 1 && balls <= 3 && strikes != 0 && strikes <= 2 && situation <= 3 && situation >= 0) {
        Play(&CrowdSounds::Get()->mSwingingStrike.mReactions[side][balls][strikes][situation]);
    }
}

// The batter swings at the last strike and misses.
void BaseballCrowd::PlaySwingingStrikeout(unsigned int side, unsigned int outs, int gameState,
                                          int situation)
{
    if (side <= 1 && outs != 0 && outs <= 3 && gameState >= 0 && gameState <= 9 && situation <= 3
        && situation >= 0) {
        Play(&CrowdSounds::Get()->mSwingingStrikeout.mReactions[side][outs][gameState][situation]);
    }
}

// A fielder catches a fly ball for an out.
void BaseballCrowd::PlayCatchOut(unsigned int side, unsigned int outs, int unk, int gameState,
                                 int situation)
{
    int flag = unk == 1;
    if (side <= 1 && outs != 0 && outs <= 3 && gameState >= 0 && gameState <= 9 && situation <= 3
        && situation >= 0) {
        Play(&CrowdSounds::Get()->mCatchOut.mReactions[side][outs][flag][gameState][situation]);
    }
}

// The next batter comes to the plate.
void BaseballCrowd::PlayNewBatter(unsigned int side, unsigned int runners, int situation)
{
    if (side <= 1 && runners <= 3 && situation >= 0 && situation <= 3 && situation >= 0) {
        Play(&CrowdSounds::Get()->mNewBatter.mReactions[side][runners][situation]);
    }
}

// A fair ball comes down.
void BaseballCrowd::PlayLandFair(unsigned int side, int depth, int situation)
{
    if (side <= 1 && depth >= 0 && depth <= 2 && situation <= 3 && situation >= 0) {
        Play(&CrowdSounds::Get()->mLandFair.mReactions[side][depth][situation]);
    }
}

// A foul ball comes down. The situation doesn't matter.
void BaseballCrowd::PlayLandFoul(unsigned int side, int hitType, int area, int obvious)
{
    if (side <= 1 && hitType >= 0 && hitType <= 4 && area >= 0 && area <= 4) {
        Play(&CrowdSounds::Get()->mLandFoul.mReactions[side][hitType][area][obvious]);
    }
}

// The batter hits a fair ball.
void BaseballCrowd::PlayHitContact(unsigned int side, int hitType, int depth, int catchable,
                                   int flightTicks, int situation)
{
    if (side <= 1 && hitType >= 0 && hitType <= 4 && depth >= 0 && depth <= 2 && situation <= 3
        && situation >= 0) {
        mFlightTicks = flightTicks;
        Play(&CrowdSounds::Get()->mHitContact.mReactions[side][hitType][depth][catchable][situation]);
    }
}

// The batter hits a foul ball.
void BaseballCrowd::PlayFoulContact(unsigned int side, int hitType, int area, int obvious, int catchable,
                                    int flightTicks, int situation)
{
    if (side <= 1 && hitType >= 0 && hitType <= 4 && area >= 0 && area <= 4 && situation <= 3
        && situation >= 0) {
        mFlightTicks = flightTicks;
        Play(&CrowdSounds::Get()->mFoulContact.mReactions[side][hitType][area][obvious][catchable][situation]);
    }
}

// A runner is out.
void BaseballCrowd::PlayForceOut(unsigned int side, unsigned int outs, int unk, int gameState,
                                 int runScored, int situation)
{
    int flag = unk == 1;
    int scored = runScored == 1;
    if (side <= 1 && outs != 0 && outs <= 3 && gameState >= 0 && gameState <= 9 && situation <= 3
        && situation >= 0) {
        Play(&CrowdSounds::Get()->mForceOut.mReactions[side][outs][flag][gameState][scored][situation]);
    }
}

// A runner comes home.
void BaseballCrowd::PlayRunScored(unsigned int side, int how, int tied, int lastPlay, int hasOuts,
                                  int situation)
{
    int tie = tied == 1;
    int last = lastPlay == 1;
    int outs = hasOuts == 1;
    if (side <= 1 && how >= 0 && how <= 4 && situation <= 3 && situation >= 0) {
        Play(&CrowdSounds::Get()->mRunScored.mReactions[side][how][tie][last][outs][situation]);
    }
}

// The batter reaches a base with a hit. The tables of HITRESLT.CSV are loaded, but the reaction comes
// from those for a run.
void BaseballCrowd::PlayHitResult(unsigned int side, int base, unsigned int runners, int unk, int runs,
                                  int situation)
{
    int flag = unk == 1;
    if (side <= 1 && runners <= 3 && runners != 0 && base <= 2 && base >= 0 && runs <= 2 && runs >= 0
        && situation <= 3 && situation >= 0) {
        Play(&CrowdSounds::Get()->mRunScored.mReactions[side][base][runners][flag][runs][situation]);
    }
}

// The batter hits a home run.
void BaseballCrowd::PlayHomeRun(unsigned int side, unsigned int runs, int situation)
{
    if (side <= 1 && runs <= 4 && runs != 0 && situation <= 3 && situation >= 0) {
        Play(&CrowdSounds::Get()->mHomeRun.mReactions[side][runs - 1][situation]);
    }
}

// A runner steals a base, or is caught.
void BaseballCrowd::PlaySteal(unsigned int side, int unk, int situation)
{
    int flag = unk == 1;
    if (side <= 1 && situation <= 3 && situation >= 0) {
        Play(&CrowdSounds::Get()->mSteal.mReactions[side][flag][situation]);
    }
}

// The pitcher keeps throwing to first base. After the second throw the home crowd has had enough of it
// if the visitors pitch, and enjoys it less and less otherwise.
void BaseballCrowd::PlayPickoffThrow(int side, unsigned int throws)
{
    if (side == 1) {
        if (throws > 3) {
            CrowdSounds::React(CROWD_OH_BOO, CROWD_MED, 0);
        } else if (throws == 3) {
            CrowdSounds::React(CROWD_OH_BOO, CROWD_LOW, 0);
        } else if (throws == 2) {
            CrowdSounds::React(CROWD_OH, CROWD_MED, 0);
        }
    } else if (side == 0) {
        if (throws > 3) {
            CrowdSounds::React(CROWD_BOO, CROWD_HIGH, 0);
        } else if (throws == 3) {
            CrowdSounds::React(CROWD_BOO, CROWD_MED, 0);
        } else if (throws == 2) {
            CrowdSounds::React(CROWD_BOO, CROWD_LOW, 0);
        }
    }
}

// A fielder catches the ball in a way that the crowd cares about.
void BaseballCrowd::PlayCatch(int side, int situation)
{
    if (side == 1) {
        switch (situation) {
        case CROWD_EARLY_CLOSE:
            CrowdSounds::React(CROWD_OH, CROWD_LOW, 0);
            break;
        case CROWD_LATE_CLOSE:
            if (rand() % 100 < 50) {
                CrowdSounds::React(CROWD_OH, CROWD_MED, 0);
            } else {
                CrowdSounds::React(CROWD_OH, CROWD_HIGH, 0);
            }
            break;
        case CROWD_HOME_BIG_LEAD:
            CrowdSounds::React(CROWD_OH, CROWD_LOW, 0);
            break;
        case CROWD_AWAY_BIG_LEAD:
            if (rand() % 100 < 25) {
                CrowdSounds::React(CROWD_BOO, CROWD_LOW, 0);
            }
            CrowdSounds::React(CROWD_BOO, CROWD_MED, 0);
            break;
        }
    } else if (side == 0) {
        switch (situation) {
        case CROWD_EARLY_CLOSE:
            CrowdSounds::React(CROWD_CHEER, CROWD_LOW, 0);
            break;
        case CROWD_LATE_CLOSE:
            if (rand() % 100 < 50) {
                CrowdSounds::React(CROWD_CHEER, CROWD_MED, 0);
            } else {
                CrowdSounds::React(CROWD_CHEER, CROWD_HIGH, 0);
            }
            break;
        case CROWD_HOME_BIG_LEAD:
            CrowdSounds::React(CROWD_CHEER, CROWD_LOW, 0);
            break;
        case CROWD_AWAY_BIG_LEAD:
            if (rand() % 100 < 50) {
                CrowdSounds::React(CROWD_CHEER, CROWD_MED, 0);
            } else {
                CrowdSounds::React(CROWD_CHEER_APPLAUSE, CROWD_MED, 0);
            }
            break;
        }
    }
}

// The crowd gets excited and stays so.
void BaseballCrowd::StartExcited()
{
    mExcitedSlot = SoundBankManager::Get()->Play(SOUND_excited_stay, 0, 0, 0, 0);
}

// The excitement ends.
void BaseballCrowd::StopExcited()
{
    if (mExcitedSlot != -1) {
        SoundBankManager::Get()->StopEvent(SOUND_excited_stay, mExcitedSlot, 0, 0, 0, 0);
    }
    mExcitedSlot = -1;
}

// The crowd gets angry and stays so.
void BaseballCrowd::StartAngry()
{
    mAngrySlot = SoundBankManager::Get()->Play(SOUND_angry_stay, 0, 0, 0, 0);
}

// The anger ends.
void BaseballCrowd::StopAngry()
{
    if (mAngrySlot != -1) {
        SoundBankManager::Get()->StopEvent(SOUND_angry_stay, mAngrySlot, 0, 0, 0, 0);
    }
    mAngrySlot = -1;
}

// The crowd knows how the play ends.
void BaseballCrowd::StopWaiting()
{
    if (mAngrySlot != -1) {
        StopAngry();
    }
    if (mExcitedSlot != -1) {
        StopExcited();
    }
    mAngrySlot = -1;
    mExcitedSlot = -1;
}

// The umpire calls a balk.
void BaseballCrowd::PlayBalk(int side, int situation)
{
    if (side == 1) {
        switch (situation) {
        case CROWD_EARLY_CLOSE:
            CrowdSounds::React(CROWD_OH, CROWD_MED, 0);
            break;
        case CROWD_LATE_CLOSE:
            CrowdSounds::React(CROWD_OH, CROWD_HIGH, 0);
            CrowdSounds::React(CROWD_ANGRY, CROWD_MED, 0);
            break;
        case CROWD_HOME_BIG_LEAD:
            CrowdSounds::React(CROWD_OH, CROWD_MED, 0);
            CrowdSounds::React(CROWD_ANGRY, CROWD_MED, 0);
            break;
        case CROWD_AWAY_BIG_LEAD:
            CrowdSounds::React(CROWD_OH_BOO, CROWD_MED, 0);
            CrowdSounds::React(CROWD_ANGRY, CROWD_MED, 0);
            break;
        }
    } else if (side == 0) {
        switch (situation) {
        case CROWD_EARLY_CLOSE:
            CrowdSounds::React(CROWD_CHEER, CROWD_MED, 0);
            break;
        case CROWD_LATE_CLOSE:
            if (rand() % 100 < 75) {
                CrowdSounds::React(CROWD_CHEER_APPLAUSE, CROWD_MED, 0);
            }
            break;
        case CROWD_HOME_BIG_LEAD:
            if (rand() % 100 < 75) {
                CrowdSounds::React(CROWD_CHEER_APPLAUSE, CROWD_LOW, 0);
            }
            break;
        case CROWD_AWAY_BIG_LEAD:
            CrowdSounds::React(CROWD_CHEER_APPLAUSE, CROWD_LOW, 0);
            break;
        }
    }
}

// A pitch hits the batter, or nearly does.
void BaseballCrowd::PlayHitByPitch(unsigned int side, int hit, int situation)
{
    int flag = hit == 1;
    if (side <= 1 && situation <= 3 && situation >= 0) {
        Play(&CrowdSounds::Get()->mHitByPitch.mReactions[side][flag][situation]);
    }
}
