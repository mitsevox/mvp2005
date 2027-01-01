// The voices around a game besides the commentators: hecklers and vendors in the stands, the chants of
// the crowd, the organ, the stadium announcer and what the fielders call to each other. The game tells
// the mixer what happens, and the mixer decides who has something to say to it. The file's name is ours.
#include "common/audio/ambientmixer.h"

#include "common/ai/physics/ball.h"
#include "common/ai/pitcher/pitcherai.h"
#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"
#include "common/database/databasetablemanager.h"
#include "common/database/ingamedata/backend.h"
#include "common/frontend/feingame.h"
#include "common/frontend/fesettings.h"
#include "common/audio/audiotables.h"
#include "common/audio/crowd.h"
#include "common/audio/speechparms.h"

#include <stdlib.h>

// The clubs that have chants or sounds of their own, by the numbers that the recordings go by.
enum
{
    TEAM_NUMBER_ANGELS = 1,
    TEAM_NUMBER_DIAMONDBACKS = 15,
    TEAM_NUMBER_DODGERS = 17,
    TEAM_NUMBER_BRAVES = 26,
    TEAM_NUMBER_METS = 29
};

// A name that the crowd can sing, and which kind of chant it fits into.
struct PlayerChant
{
    int mName;
    int mType;
};

enum
{
    NUM_PLAYER_CHANTS = 68
};

static const char* gAmbientTag = "amb";
// Whether a chant is for the whole team. One for a player ends when the player is out.
static const int gIsTeamChant[NUM_CHANTS] = {
    true, // CHANT_HOME_TEAM_INTENSITY_1
    true, // CHANT_HOME_TEAM_INTENSITY_2
    false, // CHANT_HOME_PLAYER_TYPE_1_INTENSITY_1
    false, // CHANT_HOME_PLAYER_TYPE_1_INTENSITY_2
    false, // CHANT_HOME_PLAYER_TYPE_2_INTENSITY_1
    false, // CHANT_HOME_PLAYER_TYPE_2_INTENSITY_2
    false, // CHANT_HOME_PLAYER_MVP
    true, // CHANT_ROAD_TEAM_GOODBYE
    false, // CHANT_ROAD_PLAYER_OVERRATED
    true, // CHANT_HOME_TEAM_ANA_RALLY_MONKEY_1_INTENSITY_1
    true, // CHANT_HOME_TEAM_ANA_RALLY_MONKEY_1_INTENSITY_2
    true, // CHANT_HOME_TEAM_ANA_RALLY_MONKEY_2_INTENSITY_1
    true, // CHANT_HOME_TEAM_ANA_RALLY_MONKEY_2_INTENSITY_2
    true, // CHANT_HOME_TEAM_ATL_TOMAHAWK
    false, // CHANT_ROAD_PLAYER_NYM_LARRY_INTENSITY_1
    false, // CHANT_ROAD_PLAYER_NYM_LARRY_INTENSITY_2
    true, // CHANT_ROAD_TEAM_ANTI_LA_INTENSITY_1
    true, // CHANT_ROAD_TEAM_ANTI_LA_INTENSITY_2
    true, // CHANT_ROAD_TEAM_ANTI_ARI_INTENSITY_1
    true, // CHANT_ROAD_TEAM_ANTI_ARI_INTENSITY_2
};

// The players that the crowd has a chant for, by the numbers of their names in the recordings, and the type of it.
static const PlayerChant gPlayerChants[NUM_PLAYER_CHANTS] = {
    {92, 0}, {95, 0}, {96, 0}, {156, 1}, {230, 0}, {250, 1}, {298, 1}, {316, 1},
    {333, 0}, {338, 0}, {404, 0}, {421, 0}, {438, 0}, {475, 0}, {503, 0}, {507, 1},
    {538, 0}, {656, 0}, {724, 0}, {805, 0}, {808, 0}, {832, 0}, {875, 1}, {1239, 0},
    {1263, 0}, {439, 0}, {4, 0}, {24, 0}, {46, 0}, {67, 0}, {79, 0}, {195, 0},
    {215, 0}, {240, 0}, {289, 0}, {339, 0}, {367, 0}, {435, 0}, {482, 0}, {483, 0},
    {510, 0}, {517, 0}, {636, 0}, {757, 0}, {761, 0}, {765, 0}, {867, 0}, {875, 0},
    {879, 0}, {880, 0}, {940, 0}, {962, 0}, {1069, 0}, {2126, 0}, {2127, 0}, {2128, 0},
    {2129, 0}, {2130, 0}, {2138, 0}, {2141, 0}, {2142, 0}, {2147, 0}, {2148, 0}, {2153, 0},
    {2161, 0}, {2164, 0}, {1363, 0}, {304, 0},
};

cAmbientAudioMixer::ActionInfo cAmbientAudioMixer::sActions[NUM_AMBIENT_ACTIONS] = {
    {AMBIENT_RETRY_CHANT, &cAmbientAudioMixer::RetryChant},
    {AMBIENT_SING_CHANT, &cAmbientAudioMixer::SingChantAction},
    {AMBIENT_CALL_FLY_BALL, &cAmbientAudioMixer::CallFlyBall},
    {AMBIENT_FIELDER_CALLS, &cAmbientAudioMixer::CallFieldersAction},
    {AMBIENT_WELCOME, &cAmbientAudioMixer::Welcome},
    {AMBIENT_START_HALF_INNING, &cAmbientAudioMixer::PlayHalfInningMusic},
    {AMBIENT_SEVENTH_INNING, &cAmbientAudioMixer::PlaySeventhInningMusic},
    {AMBIENT_FINAL_SCORE, &cAmbientAudioMixer::AnnounceFinalScore},
    {AMBIENT_WINNING_PITCHER, &cAmbientAudioMixer::AnnounceWinningPitcher},
    {AMBIENT_LOSING_PITCHER, &cAmbientAudioMixer::AnnounceLosingPitcher},
    {AMBIENT_SAVING_PITCHER, &cAmbientAudioMixer::AnnounceSavingPitcher},
    {AMBIENT_GOODBYE, &cAmbientAudioMixer::SayGoodbye},
    {AMBIENT_NEXT_VISITOR, &cAmbientAudioMixer::AnnounceNextVisitor},
    {AMBIENT_RESET, &cAmbientAudioMixer::ResetAction},
    {AMBIENT_FOUL, &cAmbientAudioMixer::AnnounceFoul},
    {AMBIENT_FOUL_IN_STANDS, &cAmbientAudioMixer::AnnounceFoulInStands},
    {AMBIENT_STRIKEOUT, &cAmbientAudioMixer::AnnounceStrikeout},
    {AMBIENT_MOUND_VISIT, &cAmbientAudioMixer::AnnounceMoundVisit},
    {AMBIENT_COLLISION, &cAmbientAudioMixer::AnnounceCollision},
    {AMBIENT_RUN_SCORED, &cAmbientAudioMixer::AnnounceRunScored},
    {AMBIENT_PICKOFFS, &cAmbientAudioMixer::AnnouncePickoffs},
    {AMBIENT_ERROR, &cAmbientAudioMixer::AnnounceError},
    {AMBIENT_HIT_BATTER, &cAmbientAudioMixer::AnnounceHitBatter},
    {AMBIENT_GREAT_THROW, &cAmbientAudioMixer::AnnounceGreatThrow},
    {AMBIENT_EJECTION, &cAmbientAudioMixer::PlayEjection},
    {AMBIENT_INTRODUCE_BATTER, &cAmbientAudioMixer::IntroduceBatter},
};

// A roll of the dice, from 0 to 99.
inline int RollPercent()
{
    int roll = rand();
    roll %= 100;
    return roll;
}

// Whether this is a chant for the calmer crowd, or the one for the most valuable player.
inline bool IsShortChant(int chant)
{
    return chant == CHANT_HOME_TEAM_INTENSITY_1 || chant == CHANT_HOME_PLAYER_TYPE_1_INTENSITY_1
        || chant == CHANT_HOME_PLAYER_TYPE_2_INTENSITY_1
        || chant == CHANT_HOME_TEAM_ANA_RALLY_MONKEY_1_INTENSITY_1
        || chant == CHANT_HOME_TEAM_ANA_RALLY_MONKEY_2_INTENSITY_1
        || chant == CHANT_ROAD_PLAYER_NYM_LARRY_INTENSITY_1
        || chant == CHANT_ROAD_TEAM_ANTI_LA_INTENSITY_1 || chant == CHANT_ROAD_TEAM_ANTI_ARI_INTENSITY_1
        || chant == CHANT_HOME_PLAYER_MVP;
}

// Starts with the values that the designers gave the hecklers, the vendors and the rallies.
cAmbientAudioMixer::cAmbientAudioMixer()
    : cTunables(0xAB6EE03F)
{
    mBatterFrequency = 10.0f;
    mPitcherFrequency = 10.0f;
    mNumOfHecklers = 10;
    mNumOfVendors = 4;
    mVendorFreq = 10.0f;
    mGenericVendor = 20;
    mDayVendor = 20;
    mNightVendor = 20;
    mStadiumVendor = 20;
    mShortRally = 30;
    mInactivityRallyFreq = 60.0f;
    mNumDelays = 0;
    mBatterHeckleTicks = 0;
    mPitcherHeckleTicks = 0;
    mVendorTicks = 0;
    mRallyTicks = 0;
    mScene = 0;
    mActive = false;
    mLead = 0;
    mIntensity = 0.0f;
    mHomeTeam = 0;
    mAwayTeam = 0;
    mBallparkTeam = 0;
    mHomeTeamID = 0;
    mAwayTeamID = 0;
    mBatter = 0;
    mPitcher = 0;
    mBattingSide = TEAM_AWAY;
    mRunnerOnFirst = false;
    mRunnerOnSecond = false;
    mRunnerOnThird = false;
    mFirstTaken = false;
    mSecondTaken = false;
    mThirdTaken = false;
    mFirstWasTaken = false;
    mSecondWasTaken = false;
    mThirdWasTaken = false;
    mRunScored = false;
    mTaunts = 0;
    mContact = false;
    mBatters = 0;
    mOuts = 0;
    mLastChantInning = 0;
    mLastChantSide = -1;
    mLastChantTime = -1.0f;
    mLastChant = CHANT_NONE;
    mChant = CHANT_NONE;
    mChantsInGame = 0;
    mChants = 0;
    mChantName = -1;
    mHasStars = false;
    mStarsChecked = false;
    mHasBothPlayers = false;
    mTimeOfDay = 0;
    mStealAttempted = false;
    mOutsOnLastPlay = 0;
    mOutsOnPlay = 0;
    mPickoffCalls = 0;
    mBatterHit = false;
    for (int i = 0; i < NUM_AMBIENT_DELAYS; ++i) {
        mDelays[i].mAction = AMBIENT_NONE;
        mDelays[i].mSide = TEAM_AWAY;
        mDelays[i].mBatter = 0;
        mDelays[i].mTicks = 0;
    }
    ResetHeckleTimers();
    ResetVendorTimer();
    ResetRallyTimer();
    ClearFielderCalls();
    for (int i = 0; i < NUM_HECKLERS; ++i) {
        mHecklerAngles[i] = (unsigned int)rand() % 0xC000 + 0x2000;
    }
    for (int i = 0; i < NUM_CHANT_STARS; ++i) {
        mAwayStars[i] = 0;
        mHomeStars[i] = 0;
    }
}

// Lists how often the hecklers, the vendors and the organ are heard.
void cAmbientAudioMixer::Register()
{
    SetTag(gAmbientTag);
    BeginGroup("HecklerInfo");
    AddInt("NumOfHecklers", &mNumOfHecklers, "1, 10", 0);
    AddFloat("BatterFrequency", &mBatterFrequency, "1.0, 100.0, 2", 0);
    AddFloat("PitcherFrequency", &mPitcherFrequency, "1.0, 100.0, 2", 0);
    EndGroup("HecklerInfo");
    BeginGroup("VendorInfo");
    AddInt("NumOfVendors", &mNumOfVendors, "1, 4", 0);
    AddFloat("VendorFreq", &mVendorFreq, "1.0, 100.0, 2", 0);
    AddInt("GenericVendor%", &mGenericVendor, "0, 100", 0);
    AddInt("DayVendor%", &mDayVendor, "0, 100", 0);
    AddInt("NightVendor%", &mNightVendor, "0, 100", 0);
    AddInt("StadiumVendor%", &mStadiumVendor, "0, 100", 0);
    EndGroup("VendorInfo");
    BeginGroup("Rally");
    AddInt("ShortRally%", &mShortRally, "0, 100", 0);
    AddFloat("InactivityRallyFreq", &mInactivityRallyFreq, "10.0, 100.0, 2", 0);
    EndGroup("Rally");
}
// Nothing to let go of.
cAmbientAudioMixer::~cAmbientAudioMixer()
{
}

// The mixer with this name (HashString) in the list of tuning records.
cAmbientAudioMixer* cAmbientAudioMixer::Find(unsigned int nameHash)
{
    return (cAmbientAudioMixer*)cTunablesList::Get()->Find(0xAB6EE03F, nameHash, 0);
}

// A new mixer for the list of tuning records.
cTunables* cAmbientAudioMixer::Create()
{
    return new (cMemHeap::sMain) cAmbientAudioMixer;
}

// Nothing has to be put back when the records are read again.
void cAmbientAudioMixer::OnLoaded(unsigned int nameHash)
{
}

// Runs once per tick: does the delayed actions whose time has come, then lets a heckler, a vendor or the
// organ be heard when it is their turn.
void cAmbientAudioMixer::Update()
{
    if (mActive == true && Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        --mBatterHeckleTicks;
        --mPitcherHeckleTicks;
        --mVendorTicks;
        --mRallyTicks;
        if (mNumDelays) {
            for (int i = 0; i < NUM_AMBIENT_DELAYS; ++i) {
                if (mDelays[i].mTicks && --mDelays[i].mTicks == 0) {
                    for (int j = 0; j < NUM_AMBIENT_ACTIONS; ++j) {
                        if (sActions[j].mAction == mDelays[i].mAction) {
                            (this->*sActions[j].mFunction)(i);
                            break;
                        }
                    }
                    --mNumDelays;
                }
            }
        }
        if (mBatterHeckleTicks <= 0) {
            HeckleBatter();
            ResetHeckleTimers();
        }
        if (mPitcherHeckleTicks <= 0) {
            HecklePitcher();
            ResetHeckleTimers();
        }
        if (mVendorTicks <= 0) {
            PlayVendor();
            ResetVendorTimer();
        }
        if (mRallyTicks <= 0) {
            int roll = RollPercent();
            if ((mBallparkTeam == 3 || mBallparkTeam == TEAM_NUMBER_METS) && roll < 40) {
                Speech_TeamRally(mBallparkTeam);
            } else if (roll < 50) {
                Speech_AnnounceRally();
            } else {
                PlayRally();
            }
            ResetRallyTimer();
        }
    }
}

// Forgets the game that was played.
void cAmbientAudioMixer::Reset()
{
    mNumDelays = 0;
    mLead = 0;
    mBatter = 0;
    mPitcher = 0;
    mRunnerOnFirst = false;
    mRunnerOnSecond = false;
    mRunnerOnThird = false;
    mRunScored = false;
    mTaunts = 0;
    mContact = false;
    mHasBothPlayers = false;
    mFirstWasTaken = false;
    mFirstTaken = false;
    mSecondWasTaken = false;
    mSecondTaken = false;
    mThirdWasTaken = false;
    mThirdTaken = false;
    mOutsOnLastPlay = 0;
    mOutsOnPlay = 0;
    mOuts = 0;
    mPickoffCalls = 0;
    mBatterHit = false;
    mIntensity = 0.0f;
    mBattingSide = TEAM_AWAY;
    ResetHeckleTimers();
    ResetVendorTimer();
    ResetRallyTimer();
    ClearFielderCalls();
    for (int i = 0; i < NUM_AMBIENT_DELAYS; ++i) {
        mDelays[i].mAction = AMBIENT_NONE;
        mDelays[i].mSide = TEAM_AWAY;
        mDelays[i].mBatter = 0;
        mDelays[i].mTicks = 0;
    }
}

// A new pitch is set up. The fielders will tell each other the outs and the runners in a moment.
void cAmbientAudioMixer::StartPlay()
{
    mFirstWasTaken = mFirstTaken;
    mSecondWasTaken = mSecondTaken;
    mThirdWasTaken = mThirdTaken;
    mOutsOnLastPlay = mOutsOnPlay;
    cPlayer** players = mScene->mPlayers;
    mFirstTaken = players[kSlotRunnerFirst] != 0;
    mSecondTaken = players[kSlotRunnerSecond] != 0;
    mThirdTaken = players[kSlotRunnerThird] != 0;
    mOutsOnPlay = 0;
    mContact = false;
    mBatterHit = false;
    mStealAttempted = false;
    mPickoffCalls = 0;
    ClearFielderCalls();
    Delay(AMBIENT_FIELDER_CALLS, (unsigned int)rand() % 60, mBattingSide, mBatter);
}

// The fielders may call everything again.
void cAmbientAudioMixer::ClearFielderCalls()
{
    for (int i = 0; i < NUM_FIELDER_CALLS; ++i) {
        mFielderCalls[i] = false;
    }
}

// Before the pitch the fielders call the outs, and two seconds later the runners.
void cAmbientAudioMixer::CallFielders()
{
    if (mScene->mUnk700->mPitcherAI->GetPhase() <= 1) {
        if (!mFielderCalls[FIELDER_CALL_OUTS]) {
            CallOuts();
            Delay(AMBIENT_FIELDER_CALLS, 120, mBattingSide, mBatter);
        } else if (!mFielderCalls[FIELDER_CALL_RUNNERS]) {
            CallRunners();
        }
    }
}

// A fielder calls how many are out, if the last play made one.
void cAmbientAudioMixer::CallOuts()
{
    if (mScene->mUnk700->mPitcherAI->GetPhase() <= 1 && !mFielderCalls[FIELDER_CALL_OUTS]) {
        if (mOutsOnLastPlay > 0) {
            int voice = 1 << (rand() % 10);
            Speech_CallOuts(CalledOutsToMask(mOuts), voice);
        }
        mFielderCalls[FIELDER_CALL_OUTS] = true;
    }
}

// A fielder calls which bases are taken, if that has changed since the last pitch.
void cAmbientAudioMixer::CallRunners()
{
    if (mScene->mUnk700->mPitcherAI->GetPhase() <= 1 && !mFielderCalls[FIELDER_CALL_RUNNERS]) {
        int voice = 1 << (rand() % 10);
        if (mFirstWasTaken != mFirstTaken || mSecondWasTaken != mSecondTaken
            || mThirdWasTaken != mThirdTaken) {
            int runners = BasesTakenToMask(mRunnerOnFirst, mRunnerOnSecond, mRunnerOnThird);
            int outs = CalledOutsToMask(mOuts);
            Speech_CallRunners(runners, outs, GameTensionToMask(mScene), voice);
        }
        mFielderCalls[FIELDER_CALL_RUNNERS] = true;
    }
}

// A fielder calls where the defense moves to.
void cAmbientAudioMixer::CallDefense(const cDefenseChangeEvent* change)
{
    int oldInfield = change->mOldInfield;
    int infield = change->mInfield;
    int oldOutfield = change->mOldOutfield;
    int outfield = change->mOutfield;
    int oldUnk14 = change->mOldUnk14;
    int unk18 = change->mUnk18;
    int oldUnk24 = change->mOldUnk24;
    int unk28 = change->mUnk28;
    int voice = 1 << (rand() % 10);
    if (oldInfield != infield) {
        switch (infield) {
        case 9:
            Speech_CallDefense(8, voice);
            break;
        case 10:
        case 11:
            Speech_CallDefense(0x10, voice);
            break;
        case 12:
        case 13:
        case 14:
            Speech_CallDefense(0x20, voice);
            break;
        case 15:
        case 16:
            Speech_CallDefense(0x40, voice);
            break;
        }
    } else if (oldOutfield != outfield) {
        switch (outfield) {
        case 11:
            Speech_CallDefense(1, voice);
            break;
        case 12:
        case 13:
            Speech_CallDefense(4, voice);
            break;
        }
    } else if (oldUnk14 != unk18) {
        switch (unk18) {
        case 3:
            Speech_CallDefense(0x20, voice);
            break;
        case 4:
        case 5:
            Speech_CallDefense(0x80, voice);
            break;
        }
    } else if (oldUnk24 != unk28) {
        if (unk28 == 3) {
            Speech_CallDefense(2, voice);
        }
    }
}

// Looks up the numbers of the club that plays on this side.
void cAmbientAudioMixer::SetTeam(int side, int unk)
{
    cInGameTeam* team = mScene->mBackend->mGame.mState->GetTeam(side);
    if (side == TEAM_HOME) {
        mHomeTeam = team->mTeamInfo.ReadInt(2, 0);
        mHomeTeamID = team->mTeamInfo.ReadInt(0, 0);
    } else {
        mAwayTeam = team->mTeamInfo.ReadInt(2, 0);
        mAwayTeamID = team->mTeamInfo.ReadInt(0, 0);
    }
}

// Starts to work for a game.
void cAmbientAudioMixer::Start(cTPScene* scene)
{
    if (!mActive && scene) {
        mScene = scene;
        mTimeOfDay = scene->mBackend->mConditions->mTimeOfDay;
        mBallparkTeam = gBallparkTeams[GetStadiumBallpark(scene->mBackend->mConditions->mStadium)];
        mActive = true;
        ResetHeckleTimers();
        ResetVendorTimer();
        ResetRallyTimer();
        ClearFielderCalls();
    }
}

// Stops with the game.
void cAmbientAudioMixer::Stop()
{
    if (mActive == true) {
        mScene = 0;
        mActive = false;
    }
}

// Who is at bat.
void cAmbientAudioMixer::SetBatter(cPlayer* batter)
{
    mBatter = batter;
    if (mPitcher && batter) {
        mHasBothPlayers = true;
    }
}

// Who is pitching.
void cAmbientAudioMixer::SetPitcher(cPlayer* pitcher)
{
    mPitcher = pitcher;
    if (pitcher && mBatter) {
        mHasBothPlayers = true;
    }
}

// Which side is at bat.
void cAmbientAudioMixer::SetBattingSide(int side)
{
    mBattingSide = side;
}

// Which bases are taken.
void cAmbientAudioMixer::SetRunners(int first, int second, int third)
{
    mRunnerOnFirst = first;
    mRunnerOnSecond = second;
    mRunnerOnThird = third;
}

// Clears what is known of the half-inning. With the road team at bat the crowd gets a chant for the home
// team, if it has not sung for an inning.
void cAmbientAudioMixer::EndHalfInning()
{
    mRunnerOnFirst = false;
    mRunnerOnSecond = false;
    mRunnerOnThird = false;
    mFirstTaken = false;
    mSecondTaken = false;
    mThirdTaken = false;
    mFirstWasTaken = false;
    mSecondWasTaken = false;
    mThirdWasTaken = false;
    mRunScored = false;
    mBatters = 0;
    mChants = 0;
    mOuts = 0;
    cInGameState* state = mScene->mBackend->mGame.mState;
    int inning = state->GetInning();
    if (state->mState.mBattingSide == TEAM_AWAY && mLastChantInning <= inning - 1) {
        ChooseInningChant();
    }
}

// Rolls whether a heckler shouts about this.
bool cAmbientAudioMixer::ChooseHeckle(int heckle)
{
    return CrowdSounds::Get()->ChooseHeckle(heckle, mLead, mIntensity);
}

// Rolls whether a heckler shouts, with a chance in percent.
bool cAmbientAudioMixer::RollHeckle(int chance)
{
    return CrowdSounds::Get()->RollHeckle(chance);
}

// Rolls whether a heckler shouts this while nothing happens.
bool cAmbientAudioMixer::ChooseGeneralHeckle(int heckle)
{
    return CrowdSounds::Get()->ChooseGeneralHeckle(heckle, mLead, mIntensity);
}

// Rolls whether the crowd sings this.
bool cAmbientAudioMixer::ChooseChant(int chant)
{
    return CrowdSounds::Get()->ChooseChant(chant, mLead, mIntensity);
}

// The hecklers wait again.
void cAmbientAudioMixer::ResetHeckleTimers()
{
    mBatterHeckleTicks = (unsigned int)(mBatterFrequency * 60.0f);
    mPitcherHeckleTicks = (unsigned int)(mPitcherFrequency * 60.0f);
}

// The organ waits again.
void cAmbientAudioMixer::ResetRallyTimer()
{
    mRallyTicks = (unsigned int)(mInactivityRallyFreq * 60.0f);
}

// The vendors wait again.
void cAmbientAudioMixer::ResetVendorTimer()
{
    mVendorTicks = (unsigned int)(mVendorFreq * 60.0f);
}

// A ball. The organ plays a few notes for the home team's batter, but not after the fourth one.
void cAmbientAudioMixer::PlayBall(unsigned int walks, unsigned int balls, int checkedSwing, int badCall)
{
    bool said = false;
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        if (mBattingSide == TEAM_HOME) {
            if (balls <= 3 && !mStealAttempted) {
                PlayShortRally();
            }
            if (ChooseHeckle(HECKLE_HOME_BATTER_BALL_POS) == true) {
                SoundBankManager::Get()->Play(SOUND_home_batter_ball_pos, 0, 0, 0, 0);
                said = true;
            }
            if (!said && checkedSwing == true && ChooseHeckle(HECKLE_CHECK_SWING_HOME_POS) == true) {
                SoundBankManager::Get()->Play(SOUND_check_swing_home_pos, 0, 0, 0, 0);
                said = true;
            }
        } else {
            if (walks > 2 && ChooseHeckle(HECKLE_HOME_PITCHER_BALL_NEG) == true) {
                SoundBankManager::Get()->Play(SOUND_home_pitcher_ball_neg, 0, 0, 0, 0);
                said = true;
            }
            if (!said && badCall == true && ChooseHeckle(HECKLE_PITCH_UMP_BAD_CALL) == true) {
                SoundBankManager::Get()->Play(SOUND_pitch_ump_bad_call, 0, 0, 0, 0);
                said = true;
            }
            if (!said && badCall == true && ChooseHeckle(HECKLE_UMP_BAD_CALL_GENERIC) == true) {
                SoundBankManager::Get()->Play(SOUND_ump_bad_call_generic, 0, 0, 0, 0);
                said = true;
            }
            if (!said && checkedSwing == true && ChooseHeckle(HECKLE_CHECK_SWING_ROAD_NEG) == true) {
                SoundBankManager::Get()->Play(SOUND_check_swing_road_neg, 0, 0, 0, 0);
                said = true;
            }
        }
        if (said == true) {
            ResetHeckleTimers();
        }
    }
    ResetRallyTimer();
}

// A strike.
void cAmbientAudioMixer::PlayStrike(int strikes, int swinging, int checkedSwing, int badCall)
{
    bool said = false;
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        if (mBattingSide == TEAM_HOME) {
            if (strikes < *gStrikesForOut && !mStealAttempted) {
                PlayShortRally();
            }
            if (strikes > 1 && !swinging && ChooseHeckle(HECKLE_HOME_BATTER_LOOKING_STRIKE) == true) {
                SoundBankManager::Get()->Play(SOUND_home_batter_looking_strike, 0, 0, 0, 0);
                said = true;
            }
            if (swinging == true) {
                if (!said && checkedSwing == true && ChooseHeckle(HECKLE_CHECK_SWING_HOME_NEG) == true) {
                    SoundBankManager::Get()->Play(SOUND_check_swing_home_neg, 0, 0, 0, 0);
                    said = true;
                } else if (ChooseHeckle(HECKLE_HOME_BATTER_SWINGING_STRIKE) == true) {
                    SoundBankManager::Get()->Play(SOUND_home_batter_swinging_strike, 0, 0, 0, 0);
                    said = true;
                }
            } else {
                if (!said && badCall == true && ChooseHeckle(HECKLE_PITCH_UMP_BAD_CALL) == true) {
                    SoundBankManager::Get()->Play(SOUND_pitch_ump_bad_call, 0, 0, 0, 0);
                    said = true;
                }
                if (!said && badCall == true && ChooseHeckle(HECKLE_UMP_BAD_CALL_GENERIC) == true) {
                    SoundBankManager::Get()->Play(SOUND_ump_bad_call_generic, 0, 0, 0, 0);
                    said = true;
                }
            }
        } else {
            if (!swinging) {
                if (ChooseHeckle(HECKLE_ROAD_BATTER_LOOKING_STRIKE) == true) {
                    SoundBankManager::Get()->Play(SOUND_road_batter_looking_strike, 0, 0, 0, 0);
                    said = true;
                }
            } else {
                if (checkedSwing == true && ChooseHeckle(HECKLE_CHECK_SWING_ROAD_POS) == true) {
                    SoundBankManager::Get()->Play(SOUND_check_swing_road_pos, 0, 0, 0, 0);
                    said = true;
                }
            }
        }
        if (said == true) {
            ResetHeckleTimers();
        }
    }
    ResetRallyTimer();
}

// A strikeout. If no heckler has anything to say to it, it counts as any other strike.
void cAmbientAudioMixer::PlayStrikeout(int swinging, unsigned int strikeouts, int checkedSwing, int badCall)
{
    bool said = false;
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        if (strikeouts > 2 && ChooseHeckle(HECKLE_POOR_HITTER) == true) {
            SoundBankManager::Get()->Play(SOUND_poor_hitter, 0, 0, 0, 0);
            said = true;
        }
        if (mBattingSide == TEAM_HOME) {
            if (!said && !swinging && ChooseHeckle(HECKLE_HOME_BATTER_LOOKING_STRIKEOUT) == true) {
                SoundBankManager::Get()->Play(SOUND_home_batter_looking_strikeout, 0, 0, 0, 0);
                said = true;
            }
            if (!said && ChooseHeckle(HECKLE_HOME_TEAM_JEERING) == true) {
                SoundBankManager::Get()->Play(SOUND_home_team_jeering, 0, 0, 0, 0);
                said = true;
            }
        } else {
            if (!swinging && !said && ChooseHeckle(HECKLE_ROAD_BATTER_LOOKING_STRIKEOUT) == true) {
                SoundBankManager::Get()->Play(SOUND_road_batter_looking_strikeout,
                                              mBatter->Get(PLAYERATTRIB_AUDIOID), 0, 0, 0);
                said = true;
            }
            if (!said && ChooseHeckle(HECKLE_ROAD_BATTER_STRIKEOUT) == true) {
                SoundBankManager::Get()->Play(SOUND_road_batter_strikeout, 0, 0, 0, 0);
                said = true;
            }
        }
        if (said == true) {
            ResetHeckleTimers();
        } else {
            PlayStrike(3, swinging, checkedSwing, badCall);
        }
        if (mBattingSide == TEAM_AWAY && swinging == true && (mOuts > 2 || RollPercent() < 50)) {
            Delay(AMBIENT_STRIKEOUT, 30, mBattingSide, mBatter);
        }
    }
    ResetRallyTimer();
}

// A ball that the pitcher threw wide on purpose.
void cAmbientAudioMixer::PlayIntentionalBall(int checkedSwing, int badCall)
{
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        bool said = false;
        if (mBattingSide == TEAM_HOME) {
            if (ChooseHeckle(HECKLE_HOME_BATTER_INTENTIONAL_BALL) == true) {
                SoundBankManager::Get()->Play(SOUND_home_batter_intentional_ball, 0, 0, 0, 0);
                said = true;
            }
            if (!said && checkedSwing == true && ChooseHeckle(HECKLE_CHECK_SWING_HOME_POS) == true) {
                SoundBankManager::Get()->Play(SOUND_check_swing_home_pos, 0, 0, 0, 0);
            }
        } else {
            if (ChooseHeckle(HECKLE_ROAD_BATTER_INTENTIONAL_BALL) == true) {
                SoundBankManager::Get()->Play(SOUND_road_batter_intentional_ball, 0, 0, 0, 0);
                said = true;
            }
            if (!said && checkedSwing == true && ChooseHeckle(HECKLE_CHECK_SWING_ROAD_NEG) == true) {
                SoundBankManager::Get()->Play(SOUND_check_swing_road_neg, 0, 0, 0, 0);
                said = true;
            }
            if (!said && badCall == true && ChooseHeckle(HECKLE_PITCH_UMP_BAD_CALL) == true) {
                SoundBankManager::Get()->Play(SOUND_pitch_ump_bad_call, 0, 0, 0, 0);
                said = true;
            }
            if (!said && badCall == true && ChooseHeckle(HECKLE_UMP_BAD_CALL_GENERIC) == true) {
                SoundBankManager::Get()->Play(SOUND_ump_bad_call_generic, 0, 0, 0, 0);
            }
        }
    }
}

// A walk. If no heckler has anything to say to it, it counts as any other ball.
void cAmbientAudioMixer::PlayWalk(unsigned int walks, int checkedSwing, int badCall)
{
    bool said = false;
    FadeRally();
    StopBatterDitty();
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        if (mBattingSide == TEAM_HOME) {
            if (ChooseHeckle(HECKLE_HOME_BATTER_WALK) == true) {
                SoundBankManager::Get()->Play(SOUND_home_batter_walk, 0, 0, 0, 0);
                said = true;
            }
            if (!said && ChooseHeckle(HECKLE_HOME_REACHED_BASE_GENERAL)) {
                SoundBankManager::Get()->Play(SOUND_home_reached_base_general, 0, 0, 0, 0);
                said = true;
            }
            if (!said && ChooseHeckle(HECKLE_HOME_REACHED_BASE_SPECIFIC)) {
                SoundBankManager::Get()->Play(SOUND_home_reached_base_specific, mHomeTeam, 0, 0, 0);
                said = true;
            }
        } else {
            if (walks > 2 && ChooseHeckle(HECKLE_ROAD_BATTER_WALK) == true) {
                SoundBankManager::Get()->Play(SOUND_road_batter_walk, 0, 0, 0, 0);
                said = true;
            }
        }
        if (said == true) {
            ResetHeckleTimers();
        } else {
            PlayBall(walks, 3, checkedSwing, badCall);
        }
    }
    ResetRallyTimer();
}

// An intentional walk.
void cAmbientAudioMixer::PlayIntentionalWalk()
{
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        if (mBattingSide == TEAM_HOME) {
            if (ChooseHeckle(HECKLE_HOME_BATTER_INTENTIONAL_WALK) == true) {
                SoundBankManager::Get()->Play(SOUND_home_batter_intentional_walk, 0, 0, 0, 0);
            }
        } else {
            if (ChooseHeckle(HECKLE_ROAD_BATTER_INTENTIONAL_WALK) == true) {
                SoundBankManager::Get()->Play(SOUND_road_batter_intentional_walk, 0, 0, 0, 0);
            }
        }
    }
    FadeRally();
    StopBatterDitty();
    ResetRallyTimer();
}

// The pitcher hits a batter. The fans of the home team mind that more each time.
void cAmbientAudioMixer::PlayHitByPitch(unsigned int hitBatters)
{
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        if (mBattingSide == TEAM_HOME) {
            if ((hitBatters == 1 && RollHeckle(20)) || (hitBatters > 1 && RollHeckle(50))) {
                SoundBankManager::Get()->Play(SOUND_home_batter_bean, 0, 0, 0, 0);
            }
        } else {
            if (hitBatters > 1 && ChooseHeckle(HECKLE_ROAD_BATTER_BEAN) == true) {
                SoundBankManager::Get()->Play(SOUND_road_batter_bean, 0, 0, 0, 0);
            }
        }
    }
    FadeRally();
    StopBatterDitty();
    ResetRallyTimer();
}

// A foul ball. The fielders call it if it can be caught close to where it lands first or to the wall, and
// the announcer warns the fans if it goes into the stands.
void cAmbientAudioMixer::PlayFoul(int catchable, int unk5, unsigned int ticks, int unk7)
{
    if (HasBothPlayers() == true) {
        int chanting = StreamPlayer::Get()->GetState(gStreamInfo[STREAM_CHANTS].mChannel);
        if (catchable) {
            cBallActor* ball = mScene->mBall;
            float landTime = ball->FindNextEventTime(FLIGHT_GROUND, 0.0f);
            if (landTime > 0.0f) {
                float wallTime = ball->FindNextEventTime(FLIGHT_BALLPARK, 0.0f);
                float standsTime = ball->FindNextEventTime(FLIGHT_OVER_WALL, 0.0f);
                COORD3 landing = ball->GetPositionAfter(landTime - ball->GetFlightTime());
                float landDistance = Length(landing) * (1.0f / 12.0f);
                if (standsTime > 0.0f && standsTime > landTime) {
                    COORD3 stands = ball->GetPositionAfter(standsTime - ball->GetFlightTime());
                    float standsDistance = Length(stands) * (1.0f / 12.0f);
                    if (standsDistance - landDistance < 25.0f) {
                        Delay(AMBIENT_CALL_FLY_BALL, (unsigned int)(landTime * 42.0f), mBattingSide, mBatter);
                    }
                } else if (wallTime > 0.0f && wallTime > landTime) {
                    COORD3 wall = ball->GetPositionAfter(wallTime - ball->GetFlightTime());
                    float wallDistance = Length(wall) * (1.0f / 12.0f);
                    if (wallDistance - landDistance < 25.0f) {
                        Delay(AMBIENT_CALL_FLY_BALL, (unsigned int)(landTime * 36.0f), mBattingSide, mBatter);
                    }
                }
            }
        } else if (unk5) {
            if (mBattingSide == TEAM_AWAY && RollPercent() < 30) {
                Delay(AMBIENT_FOUL, ticks / 2, mBattingSide, mBatter);
            }
        } else if (unk7) {
            if (mBattingSide == TEAM_AWAY && RollPercent() < 30) {
                Delay(AMBIENT_FOUL_IN_STANDS, ticks / 2, mBattingSide, mBatter);
            }
        }
        if (!chanting && mChant != CHANT_NONE) {
            SingChant(false);
        } else if (mBattingSide == TEAM_HOME) {
            PlayShortRally();
        }
    }
}

// A pitch that nearly hits the batter.
void cAmbientAudioMixer::PlayNearlyHitByPitch(unsigned int hitBatters)
{
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        if (mBattingSide == TEAM_HOME) {
            if ((hitBatters == 0 && RollHeckle(20)) || (hitBatters > 0 && RollHeckle(50))) {
                SoundBankManager::Get()->Play(SOUND_home_batter_nearly_bean, 0, 0, 0, 0);
            }
        } else {
            if (ChooseHeckle(HECKLE_ROAD_BATTER_NEARLY_BEAN) == true) {
                SoundBankManager::Get()->Play(SOUND_road_batter_nearly_bean, 0, 0, 0, 0);
            }
        }
    }
}

// The game is over. The announcer reads the score and the pitchers of the decision, and sees the fans off.
void cAmbientAudioMixer::PlayEndOfGame(int unk)
{
    bool said = false;
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        if (ChooseHeckle(HECKLE_END_OF_GAME_NEG_GENERIC) == true) {
            SoundBankManager::Get()->Play(SOUND_end_of_game_neg_generic, 0, 0, 0, 0);
            said = true;
        }
        if (!said && ChooseHeckle(HECKLE_END_OF_GAME_POS_GENERIC)) {
            SoundBankManager::Get()->Play(SOUND_end_of_game_pos_generic, 0, 0, 0, 0);
        }
    }
    Delay(AMBIENT_FINAL_SCORE, 120, mBattingSide, mBatter);
    Delay(AMBIENT_WINNING_PITCHER, 300, mBattingSide, mBatter);
    Delay(AMBIENT_LOSING_PITCHER, 480, mBattingSide, mBatter);
    Delay(AMBIENT_SAVING_PITCHER, 660, mBattingSide, mBatter);
    if (unk) {
        Delay(AMBIENT_NEXT_VISITOR, 840, mBattingSide, mBatter);
    }
    Delay(AMBIENT_GOODBYE, 1020, mBattingSide, mBatter);
    Delay(AMBIENT_RESET, 1200, mBattingSide, mBatter);
}

// A pitch hits a batter of the home team.
void cAmbientAudioMixer::SetBatterHit()
{
    if (mBattingSide == TEAM_HOME) {
        mBatterHit = true;
    }
}

// At the end of the play the announcer mentions a batter that was hit, unless they have left.
void cAmbientAudioMixer::EndPlay()
{
    if (mBattingSide == TEAM_HOME && mBatterHit && !mBatter->mFlag04_2) {
        Delay(AMBIENT_HIT_BATTER, 60, mBattingSide, mBatter);
    }
}

// A runner runs into the catcher.
void cAmbientAudioMixer::PlayCollision()
{
    Delay(AMBIENT_COLLISION, 50, mBattingSide, mBatter);
}

// A fielder makes an error. The hecklers have more to say when it is not the first one.
void cAmbientAudioMixer::PlayFieldingError(int errors)
{
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        bool said = false;
        if (errors > 1 && ChooseHeckle(HECKLE_POOR_FIELDING)) {
            SoundBankManager::Get()->Play(SOUND_poor_fielding, 0, 0, 0, 0);
            said = true;
        }
        if (!said && ChooseHeckle(HECKLE_FIELDING_ERROR)) {
            SoundBankManager::Get()->Play(SOUND_fielding_error, 0, 0, 0, 0);
        }
    }
}

// A run scores. The announcer mentions the first one of the half-inning.
void cAmbientAudioMixer::PlayRunScored()
{
    if (mBattingSide == TEAM_HOME && !mRunScored) {
        Delay(AMBIENT_RUN_SCORED, 60, mBattingSide, mBatter);
    }
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        if (mBattingSide == TEAM_HOME) {
            if (ChooseHeckle(HECKLE_HOME_RUN_SCORED) == true) {
                SoundBankManager::Get()->Play(SOUND_home_run_scored, 0, 0, 0, 0);
            }
        } else {
            if (ChooseHeckle(HECKLE_ROAD_RUN_SCORED) == true) {
                SoundBankManager::Get()->Play(SOUND_road_run_scored, 0, 0, 0, 0);
            }
        }
    }
    mRunScored = true;
    ResetRallyTimer();
}

// The announcer mentions every fourth throw to a base.
void cAmbientAudioMixer::PlayPickoffs(int throws)
{
    if ((throws & 3) == 0 && (throws >> 2) > mPickoffCalls) {
        Delay(AMBIENT_PICKOFFS, 30, mBattingSide, mBatter);
    }
}

// The announcer mentions an error of the road team, unless it is of kind 1 (unknown which that is).
void cAmbientAudioMixer::PlayError(int kind)
{
    if (mBattingSide == TEAM_HOME && kind != 1) {
        Delay(AMBIENT_ERROR, 120, mBattingSide, mBatter);
    }
}

// A runner tries to steal a base. If the hecklers miss it, a fielder calls it.
void cAmbientAudioMixer::PlaySteal()
{
    mStealAttempted = true;
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        bool said = false;
        if (mBattingSide == TEAM_HOME) {
            if (ChooseHeckle(HECKLE_HOME_ATTEMPT_STEAL) == true) {
                SoundBankManager::Get()->Play(SOUND_home_attempt_steal, 0, 0, 0, 0);
                said = true;
            }
        } else {
            if (ChooseHeckle(HECKLE_ROAD_ATTEMPT_STEAL) == true) {
                SoundBankManager::Get()->Play(SOUND_road_attempt_steal, 0, 0, 0, 0);
                said = true;
            }
        }
        if (!said) {
            Speech_CallSteal(1 << (rand() % 10));
        }
    }
}

// The home team makes a great catch.
void cAmbientAudioMixer::PlayGreatCatch()
{
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        if (mBattingSide != TEAM_HOME) {
            if (ChooseHeckle(HECKLE_HOME_SPECTACULAR_CATCH) == true) {
                SoundBankManager::Get()->Play(SOUND_home_spectacular_catch, 0, 0, 0, 0);
            }
        }
    }
}

// The home team makes a great throw.
void cAmbientAudioMixer::PlayGreatThrow()
{
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        if (mBattingSide != TEAM_HOME) {
            if (ChooseHeckle(HECKLE_HOME_SPECTACULAR_THROW) == true) {
                SoundBankManager::Get()->Play(SOUND_home_spectacular_throw, 0, 0, 0, 0);
            }
            Delay(AMBIENT_GREAT_THROW, 40, mBattingSide, mBatter);
        }
    }
}

// A new batter comes to the plate: music for the home team's, an introduction, and perhaps a chant.
void cAmbientAudioMixer::StartBatter(cPlayer* batter)
{
    if (!mStarsChecked) {
        FindStars();
        mStarsChecked = true;
    }
    if (mChant != CHANT_NONE && gIsTeamChant[mChant] != true
        && mChant != CHANT_ROAD_PLAYER_NYM_LARRY_INTENSITY_1
        && mChant != CHANT_ROAD_PLAYER_NYM_LARRY_INTENSITY_2) {
        mChant = CHANT_NONE;
    }
    mTaunts = 0;
    mPickoffCalls = 0;
    ++mBatters;
    SetBatter(batter);
    if (mBattingSide == TEAM_HOME) {
        PlayBatterDitty();
        Delay(AMBIENT_INTRODUCE_BATTER, 60, mBattingSide, mBatter);
    } else {
        Delay(AMBIENT_INTRODUCE_BATTER, 1, mBattingSide, mBatter);
    }
    if (mChant == CHANT_NONE && Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        if (mBattingSide == TEAM_HOME) {
            ChooseChantForRunners();
            ChooseTeamChant();
        } else {
            ChooseChantAgainst();
        }
        Delay(AMBIENT_SING_CHANT, 100, mBattingSide, mBatter);
    }
    ResetRallyTimer();
}

// The hecklers laugh at a slow runner of the road team who is out.
void cAmbientAudioMixer::PlayPoorRunner(cPlayer* runner)
{
    if (mBattingSide == TEAM_AWAY && runner->Get(PLAYERATTRIB_SPEED) < 60.0f) {
        if (ChooseHeckle(HECKLE_POOR_RUNNER)) {
            SoundBankManager::Get()->Play(SOUND_poor_runner, 0, 0, 0, 0);
        }
    }
}

// A runner is out. The chants for a batter end with them, and the outs of the road team bring others.
void cAmbientAudioMixer::PlayOut(int outs, int putOut, cPlayer* runner, int badCall, int unk8,
                                 unsigned int base, int unk10)
{
    ++mOutsOnPlay;
    mOuts = outs;
    if (mChant != CHANT_NONE && runner) {
        if (outs == 3) {
            mChant = CHANT_NONE;
        } else if (gIsTeamChant[mChant] == false) {
            if (runner == mBatter) {
                mChant = CHANT_NONE;
            }
        } else if (gIsTeamChant[mChant] == true) {
            if (mChant == CHANT_HOME_TEAM_ATL_TOMAHAWK) {
                mChant = CHANT_NONE;
            }
        }
    }
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        bool said = false;
        if (mBattingSide == TEAM_HOME) {
            if (badCall == true) {
                if (ChooseHeckle(HECKLE_UMP_BAD_CALL_GENERIC) == true) {
                    SoundBankManager::Get()->Play(SOUND_ump_bad_call_generic, 0, 0, 0, 0);
                }
            }
        } else {
            ChooseRivalChant(outs, putOut, runner);
            ChooseOverratedChant(runner);
            if (putOut == 1) {
                ChooseLarryChant(runner);
            }
            if (ChooseHeckle(HECKLE_ROAD_TEAM_GENERAL_OUT) == true) {
                SoundBankManager::Get()->Play(SOUND_road_team_general_out, 0, 0, 0, 0);
                said = true;
            }
            if (!said && ChooseHeckle(HECKLE_ROAD_PLAYER_GENERAL_OUT)) {
                SoundBankManager::Get()->Play(SOUND_road_player_general_out, 0, 0, 0, 0);
            }
        }
    }
    if (unk8 && mBattingSide == TEAM_AWAY && unk10 == 1 && base <= 2) {
        Delay(AMBIENT_GREAT_THROW, 40, 1, mBatter);
    }
    FadeRally();
    ResetRallyTimer();
}

// The runs that both teams have.
void cAmbientAudioMixer::SetScore(int home, int away)
{
    mLead = home - away;
}

// How far the game has come.
void cAmbientAudioMixer::SetInning(unsigned int inning, unsigned int innings)
{
    mIntensity = (float)inning / (float)innings;
}

// A heckler shouts at the batter between two pitches. For two of the names there is no recording.
void cAmbientAudioMixer::HeckleBatter()
{
    bool said = false;
    bool hasName = true;
    int number = mBatter->Get(PLAYERATTRIB_AUDIOID);
    if (number == 250 || number == 917) {
        hasName = false;
    }
    int state = mScene->mUnk700->mPitcherAI->GetPhase();
    if (state >= 1 && state <= 2 && Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        if (mBattingSide == TEAM_HOME) {
            if (ChooseGeneralHeckle(GENERAL_HECKLE_HOME_BATTER_GENERAL) == true) {
                SoundBankManager::Get()->Play(SOUND_home_batter_general, 0, 0, 0, 0);
                said = true;
            }
            if (hasName == true && !said
                && ChooseGeneralHeckle(GENERAL_HECKLE_HOME_BATTER_SPECIFIC) == true) {
                SoundBankManager::Get()->Play(SOUND_home_batter_specific,
                                              mBatter->Get(PLAYERATTRIB_AUDIOID), 0, 0, 0);
            }
        } else {
            if (hasName == true && !said
                && ChooseGeneralHeckle(GENERAL_HECKLE_ROAD_PLAYER_TAUNTING_SPECIFIC) == true
                && mTaunts <= 1 && mBatters > 1) {
                SoundBankManager::Get()->Play(SOUND_road_player_taunting_specific,
                                              mBatter->Get(PLAYERATTRIB_AUDIOID), 0, 0, 0);
                ++mTaunts;
            }
        }
    }
}

// A heckler shouts at the pitcher of the road team between two pitches.
void cAmbientAudioMixer::HecklePitcher()
{
    bool said = false;
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        if (mBattingSide == TEAM_HOME) {
            if (ChooseGeneralHeckle(GENERAL_HECKLE_HOME_PITCHER_GENERAL) == true) {
                SoundBankManager::Get()->Play(SOUND_home_pitcher_general, 0, 0, 0, 0);
                said = true;
            }
            if (!said && ChooseGeneralHeckle(GENERAL_HECKLE_HOME_PICTHER_SPECIFIC) == true) {
                SoundBankManager::Get()->Play(SOUND_home_pitcher_specific,
                                              mPitcher->Get(PLAYERATTRIB_AUDIOID), 0, 0, 0);
            }
        }
    }
}

// A vendor calls out something to eat or drink. A ballpark that the user has built sells only what is on
// its own list.
void cAmbientAudioMixer::PlayVendor()
{
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        int roll = RollPercent();
        if (GetStadiumBallpark(mScene->mBackend->mConditions->mStadium) == PARK_OWNER) {
            int count;
            const int* items = mScene->mBackend->mConditions->GetStandGoods(&count);
            if (count > 0) {
                SoundBankManager::Get()->Play(SOUND_vendor_create_ballpark,
                                              items[count > 0 ? rand() % count : 0] + 101, 0, 0, 0);
            }
        } else {
            int genericChance;
            int chance;
            switch (mTimeOfDay) {
            case 0:
                genericChance = mGenericVendor + mDayVendor;
                chance = genericChance + mStadiumVendor;
                if (roll <= chance) {
                    if (roll <= genericChance) {
                        SoundBankManager::Get()->Play(SOUND_vendor_generic, 0, 0, 0, 0);
                    } else {
                        SoundBankManager::Get()->Play(SOUND_vendor_specific, mBallparkTeam, 0, 0, 0);
                    }
                }
                break;
            case 1:
            case 2:
                genericChance = mGenericVendor + mNightVendor;
                chance = genericChance + mStadiumVendor;
                if (roll <= chance) {
                    if (roll <= genericChance) {
                        SoundBankManager::Get()->Play(SOUND_vendor_generic, 0, 0, 0, 0);
                    } else {
                        SoundBankManager::Get()->Play(SOUND_vendor_specific, mBallparkTeam, 0, 0, 0);
                    }
                }
                break;
            }
        }
    }
}

// The ball is hit.
void cAmbientAudioMixer::PlayContact()
{
    mContact = true;
    ResetRallyTimer();
    StopBatterDitty();
}

// The organ plays a few notes, if it is not busy.
void cAmbientAudioMixer::PlayShortRally()
{
    int state = StreamPlayer::Get()->GetState(STREAM_CHANNEL_MUSIC);
    if (Commentary::Get()->IsReady() == true && !state && RollPercent() <= mShortRally) {
        Speech_OrganShortRally();
    }
}

// The organ plays to wake up the crowd.
void cAmbientAudioMixer::PlayRally()
{
    int state = StreamPlayer::Get()->GetState(STREAM_CHANNEL_MUSIC);
    if (Commentary::Get()->IsReady() == true && !state) {
        Speech_OrganRally();
    }
}

// Has one of the actions done some ticks from now. Tells whether there was room to remember it.
bool cAmbientAudioMixer::Delay(int action, int ticks, int side, cPlayer* batter)
{
    bool added = false;
    for (int i = 0; i < NUM_AMBIENT_DELAYS; ++i) {
        if (!mDelays[i].mTicks) {
            mDelays[i].mTicks = ticks;
            mDelays[i].mAction = action;
            mDelays[i].mBatter = batter;
            mDelays[i].mSide = side;
            ++mNumDelays;
            added = true;
            break;
        }
    }
    return added;
}

// The crowd sings the chant that was chosen.
void cAmbientAudioMixer::SingChantAction(int entry)
{
    SingChant(false);
}

// The announcer introduces the batter with their position.
void cAmbientAudioMixer::IntroduceBatter(int entry)
{
    int number = mBatter->Get(PLAYERATTRIB_AUDIOID);
    bool recorded = number >= 20000;
    if (recorded) {
        number -= 20000;
    }
    int position = mBatter->mInt460;
    if (!position
        && !CanPlayPosition(POSITION_PITCHER, mBatter->Get(PLAYERATTRIB_PRIMARY_POSITION),
                        mBatter->Get(PLAYERATTRIB_SECONDARY_POSITION))) {
        position = -1;
    }
    int positionBit = PositionToBit(position);
    int sideMask = TeamSideToMask(mBattingSide);
    Speech_IntroduceBatter(positionBit, number, sideMask, BoolToMask(recorded));
}

// The crowd sings the batter's name, once the organ is quiet and if the same batter is still up.
void cAmbientAudioMixer::RetryChant(int entry)
{
    if (HasBothPlayers() && mDelays[entry].mBatter == mBatter && mDelays[entry].mSide == mBattingSide) {
        if (!StreamPlayer::Get()->GetState(gStreamInfo[STREAM_RALLY].mChannel)) {
            if (ChooseChant(CHANT_HOME_PLAYER_TYPE_1_INTENSITY_1) == true) {
                mChant = CHANT_HOME_PLAYER_TYPE_1_INTENSITY_1;
                mChantName = mBatter->Get(PLAYERATTRIB_AUDIOID);
                SingChant(true);
            } else if (ChooseChant(CHANT_HOME_PLAYER_TYPE_1_INTENSITY_2) == true) {
                mChant = CHANT_HOME_PLAYER_TYPE_1_INTENSITY_2;
                mChantName = mBatter->Get(PLAYERATTRIB_AUDIOID);
                SingChant(true);
            } else if (ChooseChant(CHANT_HOME_PLAYER_TYPE_2_INTENSITY_1) == true) {
                mChant = CHANT_HOME_PLAYER_TYPE_2_INTENSITY_1;
                mChantName = mBatter->Get(PLAYERATTRIB_AUDIOID);
                SingChant(true);
            } else if (ChooseChant(CHANT_HOME_PLAYER_TYPE_2_INTENSITY_2) == true) {
                mChant = CHANT_HOME_PLAYER_TYPE_2_INTENSITY_2;
                mChantName = mBatter->Get(PLAYERATTRIB_AUDIOID);
                SingChant(true);
            }
        } else {
            Delay(AMBIENT_RETRY_CHANT, 30, mBattingSide, mBatter);
        }
    }
}

// Remembers when the crowd sang what.
void cAmbientAudioMixer::EndChant()
{
    mLastChantInning = mScene->mBackend->mGame.mState->GetInning() + 1;
    mLastChantSide = mScene->mBackend->mGame.mState->mState.GetFieldingSide();
    mLastChantTime = mScene->GetLastFrameTime();
    mLastChant = mChant;
    mChant = CHANT_NONE;
    ++mChantsInGame;
    ++mChants;
}

// Fades out what the organ or the crowd is at.
void cAmbientAudioMixer::FadeRally()
{
    if (StreamPlayer::Get()->GetState(STREAM_CHANNEL_MUSIC) == STREAM_PLAYING) {
        StreamPlayer::Get()->FadeOut(STREAM_CHANNEL_MUSIC, 2500);
    }
}

// Ends the batter's music, and the organ's.
void cAmbientAudioMixer::StopBatterDitty()
{
    int state = StreamPlayer::Get()->GetState(STREAM_CHANNEL_MUSIC);
    int stream = StreamPlayer::Get()->GetStream(STREAM_CHANNEL_MUSIC);
    if (state && stream == STREAM_RALLY) {
        StreamPlayer::Get()->FadeOut(STREAM_CHANNEL_MUSIC, 1200);
    }
    SoundBankManager::Get()->Play(SOUND_batter_ditty_kill, 0, 0, 0, 0);
}

// The pitcher throws.
void cAmbientAudioMixer::PlayPitch()
{
    StopBatterDitty();
}

// Plays the music that the batter has chosen to walk up to.
void cAmbientAudioMixer::PlayBatterDitty()
{
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        if (StreamPlayer::Get()->GetState(STREAM_CHANNEL_MUSIC)
            && StreamPlayer::Get()->GetStream(STREAM_CHANNEL_MUSIC) == STREAM_RALLY) {
            StreamPlayer::Get()->FadeOut(STREAM_CHANNEL_MUSIC, 1000);
        }
        int ditty = mBatter->Get(PLAYERATTRIB_DITTY);
        SoundBankManager::Get()->Play(SOUND_batter_dit, ditty, 0, 0, 0);
    }
}

// Chooses a chant with the batter's name, for the names that the crowd has recordings of.
void cAmbientAudioMixer::ChoosePlayerChant(int withSecondType)
{
    if (mChant == CHANT_NONE && HasBothPlayers() == true) {
        int i = 0;
        int number = mBatter->Get(PLAYERATTRIB_AUDIOID);
        bool found = false;
        for (; i < NUM_PLAYER_CHANTS; ++i) {
            if (number == gPlayerChants[i].mName) {
                found = true;
                break;
            }
        }
        if (found == true) {
            if (gPlayerChants[i].mType == 0) {
                if (ChooseChant(CHANT_HOME_PLAYER_TYPE_1_INTENSITY_1) == true) {
                    mChantName = number;
                    mChant = CHANT_HOME_PLAYER_TYPE_1_INTENSITY_1;
                } else if (ChooseChant(CHANT_HOME_PLAYER_TYPE_1_INTENSITY_2) == true) {
                    mChantName = number;
                    mChant = CHANT_HOME_PLAYER_TYPE_1_INTENSITY_2;
                }
            } else if (withSecondType == true && gPlayerChants[i].mType == 1) {
                if (ChooseChant(CHANT_HOME_PLAYER_TYPE_2_INTENSITY_1) == true) {
                    mChantName = number;
                    mChant = CHANT_HOME_PLAYER_TYPE_2_INTENSITY_1;
                } else if (ChooseChant(CHANT_HOME_PLAYER_TYPE_2_INTENSITY_2) == true) {
                    mChantName = number;
                    mChant = CHANT_HOME_PLAYER_TYPE_2_INTENSITY_2;
                }
            }
        }
    }
}

// The crowd sings that a star of either team is the most valuable player.
void cAmbientAudioMixer::ChooseMvpChant(cPlayer* player)
{
    if (mChant == CHANT_NONE && mHasStars == true && player) {
        int id = player->mInt704;
        for (int i = 0; i < NUM_CHANT_STARS; ++i) {
            if (id == mHomeStars[i] || id == mAwayStars[i]) {
                mChant = CHANT_HOME_PLAYER_MVP;
                mChantName = player->Get(PLAYERATTRIB_AUDIOID);
            }
        }
    }
}

// Chooses a chant for a batter of the home team who has a hit.
void cAmbientAudioMixer::ChooseChantForBatter()
{
    if (mChant == CHANT_NONE && mBattingSide == TEAM_HOME) {
        ChooseMvpChant(mBatter);
        ChoosePlayerChant(false);
    }
}

// Chooses a chant for a fielder of the home team who has caught the ball.
void cAmbientAudioMixer::ChooseChantForCatch(cPlayer* player)
{
    if (mChant == CHANT_NONE && mBattingSide == TEAM_AWAY && player) {
        ChooseMvpChant(player);
        ChoosePlayerChant(false);
    }
}

// With a runner in scoring position the crowd sings for the batter.
void cAmbientAudioMixer::ChooseChantForRunners()
{
    if (mChant == CHANT_NONE && (mRunScored == true || mRunnerOnSecond == true || mRunnerOnThird == true)) {
        ChooseMvpChant(mBatter);
        ChoosePlayerChant(true);
    }
}

// Chooses a chant against the batter of the road team.
void cAmbientAudioMixer::ChooseChantAgainst()
{
    if (mChant == CHANT_NONE) {
        ChooseOverratedChant(mBatter);
        ChooseLarryChant(mBatter);
    }
}

// The crowd calls a star of the road team overrated.
void cAmbientAudioMixer::ChooseOverratedChant(cPlayer* player)
{
    if (mChant == CHANT_NONE && player && player->Get(PLAYERATTRIB_STARPOWER) == 4
        && ChooseChant(CHANT_ROAD_PLAYER_OVERRATED) == true) {
        mChant = CHANT_ROAD_PLAYER_OVERRATED;
    }
}

// With a runner in scoring position the crowd sings for the home team. Anaheim has its rally monkey and
// Atlanta its tomahawk.
void cAmbientAudioMixer::ChooseTeamChant()
{
    if (mChant == CHANT_NONE && (mRunScored == true || mRunnerOnSecond == true || mRunnerOnThird == true)) {
        if (mHomeTeam == TEAM_NUMBER_ANGELS) {
            if (ChooseChant(CHANT_HOME_TEAM_ANA_RALLY_MONKEY_1_INTENSITY_1) == true) {
                mChant = CHANT_HOME_TEAM_ANA_RALLY_MONKEY_1_INTENSITY_1;
            } else if (ChooseChant(CHANT_HOME_TEAM_ANA_RALLY_MONKEY_1_INTENSITY_2) == true) {
                mChant = CHANT_HOME_TEAM_ANA_RALLY_MONKEY_1_INTENSITY_2;
            } else if (ChooseChant(CHANT_HOME_TEAM_ANA_RALLY_MONKEY_2_INTENSITY_1) == true) {
                mChant = CHANT_HOME_TEAM_ANA_RALLY_MONKEY_2_INTENSITY_1;
            } else if (ChooseChant(CHANT_HOME_TEAM_ANA_RALLY_MONKEY_2_INTENSITY_2) == true) {
                mChant = CHANT_HOME_TEAM_ANA_RALLY_MONKEY_2_INTENSITY_2;
            }
        }
        if (mChant == CHANT_NONE && mHomeTeam == TEAM_NUMBER_BRAVES
            && ChooseChant(CHANT_HOME_TEAM_ATL_TOMAHAWK) == true) {
            mChant = CHANT_HOME_TEAM_ATL_TOMAHAWK;
        }
        if (mChant == CHANT_NONE && mHomeTeam != TEAM_NUMBER_BRAVES && mHomeTeam != 13) {
            if (ChooseChant(CHANT_HOME_TEAM_INTENSITY_1) == true) {
                mChant = CHANT_HOME_TEAM_INTENSITY_1;
            } else if (ChooseChant(CHANT_HOME_TEAM_INTENSITY_2) == true) {
                mChant = CHANT_HOME_TEAM_INTENSITY_2;
            }
        }
    }
}

// After an out with nobody on, or a half-inning without a run, the crowds that like Los Angeles or
// Arizona least sing against them.
void cAmbientAudioMixer::ChooseRivalChant(int outs, int putOut, cPlayer* player)
{
    if (mChant == CHANT_NONE
        && ((putOut == 1 && !mRunnerOnFirst && !mRunnerOnSecond && !mRunnerOnThird)
            || (outs == 3 && !mRunScored))) {
        if (mChant == CHANT_NONE && mAwayTeam == TEAM_NUMBER_DODGERS
            && (mHomeTeam == TEAM_NUMBER_ANGELS || mHomeTeam == TEAM_NUMBER_DIAMONDBACKS || mHomeTeam == 16
                || mHomeTeam == 18 || mHomeTeam == 19)) {
            if (ChooseChant(CHANT_ROAD_TEAM_ANTI_LA_INTENSITY_1) == true) {
                mChant = CHANT_ROAD_TEAM_ANTI_LA_INTENSITY_1;
            } else if (ChooseChant(CHANT_ROAD_TEAM_ANTI_LA_INTENSITY_2) == true) {
                mChant = CHANT_ROAD_TEAM_ANTI_LA_INTENSITY_2;
            }
        }
        if (mChant == CHANT_NONE && mAwayTeam == TEAM_NUMBER_DIAMONDBACKS && mHomeTeam == 19) {
            if (ChooseChant(CHANT_ROAD_TEAM_ANTI_ARI_INTENSITY_1) == true) {
                mChant = CHANT_ROAD_TEAM_ANTI_ARI_INTENSITY_1;
            } else if (ChooseChant(CHANT_ROAD_TEAM_ANTI_ARI_INTENSITY_2) == true) {
                mChant = CHANT_ROAD_TEAM_ANTI_ARI_INTENSITY_2;
            }
        }
    }
}

// In New York the crowd sings "Larry" at one batter of Atlanta.
void cAmbientAudioMixer::ChooseLarryChant(cPlayer* player)
{
    if (mChant == CHANT_NONE && mAwayTeam == TEAM_NUMBER_BRAVES && mHomeTeam == TEAM_NUMBER_METS && player) {
        int number = player->Get(PLAYERATTRIB_AUDIOID);
        if (number == 438) {
            if (ChooseChant(CHANT_ROAD_PLAYER_NYM_LARRY_INTENSITY_1) == true) {
                mChantName = number;
                mChant = CHANT_ROAD_PLAYER_NYM_LARRY_INTENSITY_1;
            } else if (ChooseChant(CHANT_ROAD_PLAYER_NYM_LARRY_INTENSITY_2) == true) {
                mChantName = number;
                mChant = CHANT_ROAD_PLAYER_NYM_LARRY_INTENSITY_2;
            }
        }
    }
}

// The crowd sings the chant that was chosen, but not more than two in a half-inning unless it must.
void cAmbientAudioMixer::SingChant(int always)
{
    bool sung = false;
    if (mChant != CHANT_NONE && Commentary::Get()->IsReady() == true
        && (mChants <= 1 || mChant == CHANT_HOME_TEAM_ATL_TOMAHAWK || always == true)) {
        sung = true;
        int length = IsShortChant(mChant) ? 1 : 2;
        int unk = GetChantVariant();
        if (length == 1) {
            unk = 1;
        }
        SoundBankManager::Get();
        switch (mChant) {
        case CHANT_HOME_TEAM_INTENSITY_1:
            Speech_ChantHomeTeam(mHomeTeam, 2);
            break;
        case CHANT_HOME_TEAM_INTENSITY_2:
            Speech_ChantHomeTeam(mHomeTeam, 2);
            break;
        case CHANT_HOME_PLAYER_TYPE_1_INTENSITY_1:
            Speech_ChantPlayerType1(mChantName, 1, 2);
            break;
        case CHANT_HOME_PLAYER_TYPE_1_INTENSITY_2:
            Speech_ChantPlayerType1(mChantName, 1, 2);
            break;
        case CHANT_HOME_PLAYER_TYPE_2_INTENSITY_1:
            Speech_ChantPlayerType2(mChantName, 1, 2);
            break;
        case CHANT_HOME_PLAYER_TYPE_2_INTENSITY_2:
            Speech_ChantPlayerType2(mChantName, 1, 2);
            break;
        case CHANT_HOME_PLAYER_MVP:
            Speech_ChantMvp(2);
            break;
        case CHANT_ROAD_TEAM_GOODBYE:
            sung = false;
            break;
        case CHANT_ROAD_PLAYER_OVERRATED:
            Speech_ChantOverrated(2);
            break;
        case CHANT_HOME_TEAM_ANA_RALLY_MONKEY_1_INTENSITY_1:
            Speech_ChantRallyMonkey(2);
            break;
        case CHANT_HOME_TEAM_ANA_RALLY_MONKEY_1_INTENSITY_2:
            Speech_ChantRallyMonkey(2);
            break;
        case CHANT_HOME_TEAM_ANA_RALLY_MONKEY_2_INTENSITY_1:
            Speech_ChantRallyMonkey(2);
            break;
        case CHANT_HOME_TEAM_ANA_RALLY_MONKEY_2_INTENSITY_2:
            Speech_ChantRallyMonkey(2);
            break;
        case CHANT_HOME_TEAM_ATL_TOMAHAWK:
            Speech_ChantTomahawk(2);
            break;
        case CHANT_ROAD_PLAYER_NYM_LARRY_INTENSITY_1:
            Speech_ChantLarry(2);
            break;
        case CHANT_ROAD_PLAYER_NYM_LARRY_INTENSITY_2:
            Speech_ChantLarry(2);
            break;
        case CHANT_ROAD_TEAM_ANTI_LA_INTENSITY_1:
            Speech_ChantAntiLA(2);
            break;
        case CHANT_ROAD_TEAM_ANTI_LA_INTENSITY_2:
            Speech_ChantAntiLA(2);
            break;
        case CHANT_ROAD_TEAM_ANTI_ARI_INTENSITY_1:
            Speech_ChantAntiARI(2);
            break;
        case CHANT_ROAD_TEAM_ANTI_ARI_INTENSITY_2:
            Speech_ChantAntiARI(2);
            break;
        default:
            sung = false;
            break;
        }
    }
    mChantName = -1;
    if (sung == true) {
        EndChant();
    }
}

// Nobody is a star yet: the lists of the most valuable players are never filled.
void cAmbientAudioMixer::FindStars()
{
    mHasStars = false;
}

// Sings the chant that is waiting.
void cAmbientAudioMixer::SingWaitingChant()
{
    SingChant(false);
}

// Ends the music for a ball in play.
void cAmbientAudioMixer::PlayBallInPlay()
{
    FadeRally();
    StopBatterDitty();
    ResetRallyTimer();
}

// Chooses a chant for the home team. The crowd is louder late in the game.
void cAmbientAudioMixer::ChooseInningChant()
{
    if (mHomeTeam != TEAM_NUMBER_BRAVES) {
        if (mHomeTeam != 13) {
            if (mIntensity < 0.34f) {
                mChant = CHANT_HOME_TEAM_INTENSITY_1;
            } else {
                mChant = CHANT_HOME_TEAM_INTENSITY_2;
            }
        }
    } else {
        mChant = CHANT_HOME_TEAM_ATL_TOMAHAWK;
    }
}

// Whether it is known who bats and who pitches.
int cAmbientAudioMixer::HasBothPlayers()
{
    return mHasBothPlayers == true && mBatter && mPitcher;
}

// Plays what the ballpark does after a home run of the home team.
void cAmbientAudioMixer::PlayHomeRunShow()
{
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        Speech_HomeRunShow(mHomeTeam, 1);
    }
}

// Plays one of the batters' tunes.
void cAmbientAudioMixer::PlayDitty7()
{
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        SoundBankManager::Get()->Play(SOUND_batter_dit, 7, 0, 0, 0);
    }
}

// The ball goes over the wall.
void cAmbientAudioMixer::PlayHomeRun()
{
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        if (mBattingSide == TEAM_HOME) {
            if (ChooseHeckle(HECKLE_HOME_HOMERUN) == true) {
                SoundBankManager::Get()->Play(SOUND_home_homerun, 0, 0, 0, 0);
            }
        } else {
            if (ChooseHeckle(HECKLE_ROAD_HOMERUN) == true) {
                SoundBankManager::Get()->Play(SOUND_road_homerun, 0, 0, 0, 0);
            }
        }
    }
}

// A half-inning starts.
void cAmbientAudioMixer::StartHalfInning()
{
    if (Commentary::Get()->IsReady() && HasBothPlayers()) {
        Delay(AMBIENT_START_HALF_INNING, 5, mBattingSide, mBatter);
    }
    EndHalfInning();
}

// The teams change sides. In the middle of the seventh inning of a full game there is music for the fans to
// stretch to.
void cAmbientAudioMixer::PlayInningBreak()
{
    if (Commentary::Get()->IsReady() && HasBothPlayers()) {
        cBackend* game = mScene->mBackend;
        int inning = game->mGame.mState->GetInning() + 1;
        int side = game->mGame.mState->mState.mBattingSide;
        int innings = game->mSettings->mInningLimit;
        if (inning == 7 && side == TEAM_AWAY && innings == 9) {
            PlaySeventhInning();
        } else {
            if (StreamPlayer::Get()->GetState(STREAM_CHANNEL_MUSIC) == STREAM_PLAYING) {
                StreamPlayer::Get()->FadeOut(STREAM_CHANNEL_MUSIC, 1200);
            }
            if (inning == 1) {
                Speech_FirstInningBreakMusic();
            } else {
                Speech_InningBreakMusic();
            }
        }
    }
    EndHalfInning();
}

// Plays the music for the start of a half-inning.
void cAmbientAudioMixer::PlayHalfInningMusic(int entry)
{
    Speech_HalfInningMusic();
}

// The announcer has something to say about a great throw.
void cAmbientAudioMixer::AnnounceGreatThrow(int entry)
{
    if (Commentary::Get()->IsReady() && HasBothPlayers()) {
        Speech_AnnounceGreatThrow();
    }
}

// The announcer has something to say about a foul ball.
void cAmbientAudioMixer::AnnounceFoul(int entry)
{
    if (Commentary::Get()->IsReady() && HasBothPlayers()) {
        Speech_AnnounceFoul();
    }
}

// The same for the other kind of foul ball.
void cAmbientAudioMixer::AnnounceFoulInStands(int entry)
{
    if (Commentary::Get()->IsReady() && HasBothPlayers()) {
        Speech_AnnounceFoulInStands();
    }
}

// The announcer has something to say about a collision at the plate.
void cAmbientAudioMixer::AnnounceCollision(int entry)
{
    if (Commentary::Get()->IsReady() && HasBothPlayers()) {
        Speech_AnnounceCollision();
    }
}

// The announcer has something to say about an error.
void cAmbientAudioMixer::AnnounceError(int entry)
{
    if (Commentary::Get()->IsReady() && HasBothPlayers()) {
        if (RollPercent() < 50) {
            Speech_AnnounceErrorOther();
        } else {
            Speech_AnnounceError();
        }
    }
}

// The announcer has something to say about a batter that was hit.
void cAmbientAudioMixer::AnnounceHitBatter(int entry)
{
    if (Commentary::Get()->IsReady() && HasBothPlayers()) {
        Speech_AnnounceHitBatter();
    }
}

// The announcer has something to say about the throws to the bases.
void cAmbientAudioMixer::AnnouncePickoffs(int entry)
{
    if (Commentary::Get()->IsReady() && HasBothPlayers()) {
        Speech_AnnouncePickoffs();
        ++mPickoffCalls;
    }
}

// The announcer has something to say about a strikeout.
void cAmbientAudioMixer::AnnounceStrikeout(int entry)
{
    if (Commentary::Get()->IsReady() && HasBothPlayers()) {
        Speech_AnnounceStrikeout();
    }
}

// The announcer says nothing about a run.
void cAmbientAudioMixer::AnnounceRunScored(int entry)
{
}

// The announcer says nothing about a visit to the mound.
void cAmbientAudioMixer::AnnounceMoundVisit(int entry)
{
}

// Two different fielders call for the same ball.
void cAmbientAudioMixer::CallCrowdedFlyBall()
{
    if (Commentary::Get()->IsReady() && HasBothPlayers()) {
        int voice = 1 << (rand() % 10);
        int otherVoice = 1 << ((voice + rand() % 9 + 1) % 10);
        Speech_CallCrowdedFlyBall(voice, otherVoice);
    }
}

// A fielder calls that the ball can be caught.
void cAmbientAudioMixer::CallFlyBall(int entry)
{
    if (Commentary::Get()->IsReady() && HasBothPlayers()) {
        Speech_CallFlyBall(1 << (rand() % 10));
    }
}

// The fielders make their calls before the pitch.
void cAmbientAudioMixer::CallFieldersAction(int entry)
{
    if (HasBothPlayers()) {
        CallFielders();
    }
}

// The fielder who takes the relay throw calls for the ball, once in a play.
void cAmbientAudioMixer::CallRelay()
{
    if (HasBothPlayers() && !mFielderCalls[FIELDER_CALL_RELAY]) {
        Speech_CallThrow(8, 1 << (rand() % 10));
        mFielderCalls[FIELDER_CALL_RELAY] = true;
    }
}

// A fielder calls which base to throw to.
void cAmbientAudioMixer::CallThrow(int base)
{
    if (HasBothPlayers()) {
        int voice = 1 << (rand() % 10);
        Speech_CallThrow(ThrowBaseToMask(base), voice);
    }
}

// A runner is safe after a throw that got away.
void cAmbientAudioMixer::PlayThrowError()
{
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        if (RollHeckle(20)) {
            SoundBankManager::Get()->Play(SOUND_throw_error, 0, 0, 0, 0);
        }
    }
}

// A starting pitcher leaves the game after this many runs.
void cAmbientAudioMixer::PlayStarterRemoved(unsigned int runs)
{
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        if (mBattingSide == TEAM_HOME) {
            if (runs > 2 && ChooseHeckle(HECKLE_ROAD_SUBBED_STARTER) == true) {
                SoundBankManager::Get()->Play(SOUND_road_subbed_starter, 0, 0, 0, 0);
            }
        } else {
            bool said = false;
            if (runs <= 2 && ChooseHeckle(HECKLE_HOME_SUBBED_STARTER) == true) {
                SoundBankManager::Get()->Play(SOUND_home_subbed_starter, 0, 0, 0, 0);
                said = true;
            }
            if (!said && runs > 3 && ChooseHeckle(HECKLE_HOME_SUBBED_STARTER_NEG) == true) {
                SoundBankManager::Get()->Play(SOUND_home_subbed_starter_neg, 0, 0, 0, 0);
            }
        }
    }
}

// A relief pitcher leaves the game after this many runs.
void cAmbientAudioMixer::PlayRelieverRemoved(unsigned int runs)
{
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        if (mBattingSide == TEAM_HOME) {
            if (runs && ChooseHeckle(HECKLE_ROAD_SUBBED_RELIEF) == true) {
                SoundBankManager::Get()->Play(SOUND_road_subbed_relief, 0, 0, 0, 0);
            }
        } else {
            if (runs <= 1 && ChooseHeckle(HECKLE_HOME_SUBBED_RELIEF) == true) {
                SoundBankManager::Get()->Play(SOUND_home_subbed_relief, 0, 0, 0, 0);
            }
        }
    }
}

// A pitcher has allowed this many hits.
void cAmbientAudioMixer::PlayHitAllowed(unsigned int hits)
{
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        if (hits > 9 && ChooseHeckle(HECKLE_POOR_PITCHER) == true) {
            SoundBankManager::Get()->Play(SOUND_poor_pitcher, 0, 0, 0, 0);
        }
    }
}

// Somebody visits the pitcher on the mound. The script that shows it tells how it goes.
void cAmbientAudioMixer::PlayMoundVisit(int script)
{
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        if (mBattingSide == TEAM_HOME) {
            switch (script) {
            case 28:
                if (ChooseHeckle(HECKLE_MOUND_VISIT_ROAD_NEUTRAL) == true) {
                    SoundBankManager::Get()->Play(SOUND_mound_visit_road_neutral, 0, 0, 0, 0);
                }
                break;
            case 29:
                if (ChooseHeckle(HECKLE_MOUND_VISIT_ROAD_POS) == true) {
                    SoundBankManager::Get()->Play(SOUND_mound_visit_road_pos, 0, 0, 0, 0);
                }
                break;
            case 30:
                if (ChooseHeckle(HECKLE_MOUND_VISIT_ROAD_NEG) == true) {
                    SoundBankManager::Get()->Play(SOUND_mound_visit_road_neg, 0, 0, 0, 0);
                }
                break;
            }
        } else {
            switch (script) {
            case 28:
                if (ChooseHeckle(HECKLE_MOUND_VISIT_HOME_NEUTRAL) == true) {
                    SoundBankManager::Get()->Play(SOUND_mound_visit_home_neutral, 0, 0, 0, 0);
                }
                break;
            case 29:
                if (ChooseHeckle(HECKLE_MOUND_VISIT_HOME_POS) == true) {
                    SoundBankManager::Get()->Play(SOUND_mound_visit_home_pos, 0, 0, 0, 0);
                }
                break;
            case 30:
                if (ChooseHeckle(HECKLE_MOUND_VISIT_HOME_NEG) == true) {
                    SoundBankManager::Get()->Play(SOUND_mound_visit_home_neg, 0, 0, 0, 0);
                }
                break;
            }
        }
    }
}

// Somebody goes to visit the pitcher of the road team.
void cAmbientAudioMixer::PlayMoundVisitStart()
{
    if (mBattingSide == TEAM_HOME) {
        Delay(AMBIENT_MOUND_VISIT, 30, mBattingSide, mBatter);
    }
}

// The umpire throws somebody out of the game.
void cAmbientAudioMixer::PlayEjectionStart(int side)
{
    Delay(AMBIENT_EJECTION, 120, mBattingSide, mBatter);
}

// The hecklers have seen somebody thrown out.
void cAmbientAudioMixer::PlayEjection(int entry)
{
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        if (mBattingSide == TEAM_HOME) {
            if (ChooseHeckle(HECKLE_EJECTION_HOME) == true) {
                SoundBankManager::Get()->Play(SOUND_ejection_home, 0, 0, 0, 0);
            }
        } else {
            if (ChooseHeckle(HECKLE_EJECTION_ROAD) == true) {
                SoundBankManager::Get()->Play(SOUND_ejection_road, 0, 0, 0, 0);
            }
        }
    }
}

// The umpire warns both teams.
void cAmbientAudioMixer::PlayWarning()
{
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        if (mBattingSide == TEAM_HOME) {
            if (ChooseHeckle(HECKLE_WARNING_ROAD) == true) {
                SoundBankManager::Get()->Play(SOUND_warning_road, 0, 0, 0, 0);
            }
        } else {
            if (ChooseHeckle(HECKLE_WARNING_HOME) == true) {
                SoundBankManager::Get()->Play(SOUND_warning_home, 0, 0, 0, 0);
            }
        }
    }
}

// The pitcher throws to a base to keep a runner close.
void cAmbientAudioMixer::PlayPickoffAttempt()
{
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        if (mBattingSide == TEAM_HOME) {
            if (ChooseHeckle(HECKLE_PICKOFF_ATTEMPT_HOMEBATTING) == true) {
                SoundBankManager::Get()->Play(SOUND_pickoff_attempt_homebatting, 0, 0, 0, 0);
            }
        } else {
            if (ChooseHeckle(HECKLE_PICKOFF_ATTEMPT_ROADBATTING) == true) {
                SoundBankManager::Get()->Play(SOUND_pickoff_attempt_roadbatting, 0, 0, 0, 0);
            }
        }
    }
}

// A double play.
void cAmbientAudioMixer::PlayDoublePlay()
{
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        if (mBattingSide == TEAM_HOME) {
            if (ChooseHeckle(HECKLE_DOUBLEPLAY_HOMEBATTING) == true) {
                SoundBankManager::Get()->Play(SOUND_doubleplay_homebatting, 0, 0, 0, 0);
            }
        } else {
            if (ChooseHeckle(HECKLE_DOUBLEPLAY_ROADBATTING) == true) {
                SoundBankManager::Get()->Play(SOUND_doubleplay_roadbatting, 0, 0, 0, 0);
            }
        }
    }
}

// A pitch gets past the catcher.
void cAmbientAudioMixer::PlayWildPitch()
{
    if (Commentary::Get()->IsReady() == true && HasBothPlayers() == true) {
        if (mBattingSide == TEAM_HOME) {
            if (ChooseHeckle(HECKLE_WILD_PITCH_ROAD) == true) {
                SoundBankManager::Get()->Play(SOUND_wild_pitch_road, 0, 0, 0, 0);
            }
        } else {
            if (ChooseHeckle(HECKLE_WILD_PITCH_HOME) == true) {
                SoundBankManager::Get()->Play(SOUND_wild_pitch_home, 0, 0, 0, 0);
            }
        }
    }
}

// The umpire calls a runner of the road team safe who was not.
void cAmbientAudioMixer::PlayBadCall()
{
    if (mBattingSide == TEAM_AWAY && ChooseHeckle(HECKLE_UMP_BAD_CALL_GENERIC) == true) {
        SoundBankManager::Get()->Play(SOUND_ump_bad_call_generic, 0, 0, 0, 0);
    }
}

// The announcer welcomes the fans of the home team.
void cAmbientAudioMixer::Welcome(int entry)
{
    Speech_AnnounceWelcome(mScene->mBackend->mGame.mState->GetTeam(TEAM_HOME)->mTeamInfo.ReadInt(2, 0));
}

// It is time for the seventh-inning stretch.
void cAmbientAudioMixer::PlaySeventhInning()
{
    Delay(AMBIENT_SEVENTH_INNING, 60, mBattingSide, mBatter);
}

// Plays the music for the seventh-inning stretch.
void cAmbientAudioMixer::PlaySeventhInningMusic(int entry)
{
    if (StreamPlayer::Get()->GetState(STREAM_CHANNEL_MUSIC) == STREAM_PLAYING) {
        StreamPlayer::Get()->FadeOut(STREAM_CHANNEL_MUSIC, 1200);
    }
    Speech_SeventhInningMusic();
}

// The announcer reads the final score.
void cAmbientAudioMixer::AnnounceFinalScore(int entry)
{
    unsigned int homeRuns = mScene->mBackend->mGame.mState->GetTeam(TEAM_HOME)->GetRuns();
    unsigned int awayRuns = mScene->mBackend->mGame.mState->GetTeam(TEAM_AWAY)->GetRuns();
    bool homeWon = homeRuns > awayRuns;
    int winner = homeWon ? TEAM_HOME : TEAM_AWAY;
    int loser = homeWon ? TEAM_AWAY : TEAM_HOME;
    cBackend* game = mScene->mBackend;
    int winningTeam = game->mGame.mState->GetTeam(winner)->mTeamInfo.ReadInt(2, 0);
    int losingTeam = game->mGame.mState->GetTeam(loser)->mTeamInfo.ReadInt(2, 0);
    int winningRuns = mScene->mBackend->mGame.mState->GetTeam(winner)->GetRuns();
    int losingRuns = mScene->mBackend->mGame.mState->GetTeam(loser)->GetRuns();
    Speech_AnnounceFinalScore(winningTeam, losingTeam, winningRuns, losingRuns);
}

// The announcer names the pitcher who takes the loss.
void cAmbientAudioMixer::AnnounceLosingPitcher(int entry)
{
    unsigned int homeRuns = mScene->mBackend->mGame.mState->GetTeam(TEAM_HOME)->GetRuns();
    unsigned int awayRuns = mScene->mBackend->mGame.mState->GetTeam(TEAM_AWAY)->GetRuns();
    int side = homeRuns > awayRuns;
    cInGameTeam* team = mScene->mBackend->mGame.mState->GetTeam(side);
    int playerID = 0;
    if (FindLosingPitcher(team, &playerID)) {
        cPlayer* pitcher = mScene->GetPlayerByID(side, playerID);
        if (pitcher) {
            int number = pitcher->Get(PLAYERATTRIB_AUDIOID);
            bool recorded = number >= 20000;
            if (recorded) {
                number -= 20000;
            }
            int sideMask = TeamSideToMask(pitcher->mInt708);
            Speech_AnnounceLosingPitcher(number, sideMask, BoolToMask(recorded));
        }
    }
}

// The announcer names the pitcher who gets the win.
void cAmbientAudioMixer::AnnounceWinningPitcher(int entry)
{
    unsigned int homeRuns = mScene->mBackend->mGame.mState->GetTeam(TEAM_HOME)->GetRuns();
    unsigned int awayRuns = mScene->mBackend->mGame.mState->GetTeam(TEAM_AWAY)->GetRuns();
    int side = homeRuns <= awayRuns;
    cInGameTeam* team = mScene->mBackend->mGame.mState->GetTeam(side);
    int playerID = 0;
    if (FindWinningPitcher(team, &playerID)) {
        cPlayer* pitcher = mScene->GetPlayerByID(side, playerID);
        if (pitcher) {
            int number = pitcher->Get(PLAYERATTRIB_AUDIOID);
            bool recorded = number >= 20000;
            if (recorded) {
                number -= 20000;
            }
            int sideMask = TeamSideToMask(pitcher->mInt708);
            Speech_AnnounceWinningPitcher(number, sideMask, BoolToMask(recorded));
        }
    }
}

// The announcer names the pitcher who gets the save, if there is one.
void cAmbientAudioMixer::AnnounceSavingPitcher(int entry)
{
    unsigned int homeRuns = mScene->mBackend->mGame.mState->GetTeam(TEAM_HOME)->GetRuns();
    unsigned int awayRuns = mScene->mBackend->mGame.mState->GetTeam(TEAM_AWAY)->GetRuns();
    int side = homeRuns <= awayRuns;
    cInGameTeam* team = mScene->mBackend->mGame.mState->GetTeam(side);
    int playerID = 0;
    if (FindSavingPitcher(team, &playerID)) {
        cPlayer* pitcher = mScene->GetPlayerByID(side, playerID);
        if (pitcher) {
            int number = pitcher->Get(PLAYERATTRIB_AUDIOID);
            bool recorded = number >= 20000;
            if (recorded) {
                number -= 20000;
            }
            int sideMask = TeamSideToMask(pitcher->mInt708);
            Speech_AnnounceSavingPitcher(number, sideMask, BoolToMask(recorded));
        }
    }
}

// The announcer thanks the fans for coming.
void cAmbientAudioMixer::SayGoodbye(int entry)
{
    Speech_AnnounceGoodbye();
}

// Invites the fans to the next games in this park, against the club that comes next.
void cAmbientAudioMixer::AnnounceNextVisitor(int entry)
{
    cBackend* game = mScene->mBackend;
    int team = game->mGame.mState->GetTeam(TEAM_HOME)->mTeamInfo.ReadInt(2, 0);
    if (game->mGame.mState->mNextVisitor > 0) {
        Speech_AnnounceNextVisitor(team, game->mGame.mState->mNextVisitor);
    }
}

// Forgets the game and ends the music, when everything has been said.
void cAmbientAudioMixer::ResetAction(int entry)
{
    Reset();
    FadeRally();
    StopBatterDitty();
}

// Asks for the mode, and answers 0 in any case.
int cAmbientAudioMixer::GetChantVariant()
{
    if (cFESettings::Get()->IsFranchise() == true || cFESettings::Get()->IsTournament()) {
    }
    return 0;
}
