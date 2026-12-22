// ambientmixer.h: the voices around a game: the hecklers, the vendors, the chants of the crowd, the
// stadium announcer and the calls of the fielders. The class name is EA's (its hash is the type id).
#ifndef UNK_AMBIENTMIXER_H
#define UNK_AMBIENTMIXER_H

#include "gamelib/tunables.h"
#include "unk/soundbank.h"

class cPlayer;
class cTPScene;

// What the ambient mixer does a while after something has happened.
enum
{
    AMBIENT_RETRY_CHANT,
    AMBIENT_SING_CHANT,
    AMBIENT_CALL_FLY_BALL,
    AMBIENT_FIELDER_CALLS,
    AMBIENT_WELCOME,
    AMBIENT_SEVENTH_INNING,
    AMBIENT_FINAL_SCORE,
    AMBIENT_WINNING_PITCHER,
    AMBIENT_LOSING_PITCHER,
    AMBIENT_SAVING_PITCHER,
    AMBIENT_UNK_A,
    AMBIENT_RESET,
    AMBIENT_GOODBYE,
    AMBIENT_FOUL,
    AMBIENT_UNK_E,
    AMBIENT_STRIKEOUT,
    AMBIENT_MOUND_VISIT,
    AMBIENT_COLLISION,
    AMBIENT_RUN_SCORED,
    AMBIENT_PICKOFFS,
    AMBIENT_ERROR,
    AMBIENT_HIT_BATTER,
    AMBIENT_START_HALF_INNING,
    AMBIENT_GREAT_THROW,
    AMBIENT_EJECTION,
    AMBIENT_INTRODUCE_BATTER,
    NUM_AMBIENT_ACTIONS,
    AMBIENT_NONE = -1
};

enum
{
    NUM_AMBIENT_DELAYS = 10,
    NUM_HECKLERS = 10,
    NUM_CHANT_STARS = 5
};

// What the fielders call once in a play. The others are not used.
enum
{
    FIELDER_CALL_OUTS,
    FIELDER_CALL_RUNNERS,
    FIELDER_CALL_UNK6 = 6,
    NUM_FIELDER_CALLS
};

// One of the actions that wait for their time.
struct AmbientDelay
{
    int mAction;
    int mSide;       // The side that was at bat when it was asked for.
    cPlayer* mBatter;
    int mTicks;      // 0 for an entry that is free.
};

// How the defense stood before and after a change.
struct DefenseChange
{
    char mPad00[0xC]; // 0x00 layout unknown
    int mOldInfield;
    int mInfield;
    int mOldUnk14;
    int mUnk18;
    int mOldOutfield;
    int mOutfield;
    int mOldUnk24;
    int mUnk28;
};

class cAmbientAudioMixer : public cTunables
{
public:
    cAmbientAudioMixer();
    virtual ~cAmbientAudioMixer();

    virtual void Register();
    virtual const char* GetName() { return GetClassName(); }
    virtual unsigned int GetTypeId() { return 0xAB6EE03F; }
    virtual cTunables* Create();
    virtual void Slot8();
    virtual void Update();
    virtual void Reset();

    void StartPlay();
    void SetTeam(int side, int unk);
    void Start(cTPScene* scene);
    void Stop();
    void SetBatter(cPlayer* batter);
    void SetPitcher(cPlayer* pitcher);
    void SetBattingSide(int side);
    void SetRunners(int first, int second, int third);
    void EndHalfInning();

    void PlayBall(unsigned int walks, unsigned int balls, int checkedSwing, int badCall);
    void PlayStrike(int strikes, int swinging, int checkedSwing, int badCall);
    void PlayStrikeout(int swinging, unsigned int strikeouts, int checkedSwing, int badCall);
    void PlayIntentionalBall(int checkedSwing, int badCall);
    void PlayWalk(unsigned int walks, int checkedSwing, int badCall);
    void PlayIntentionalWalk();
    void PlayHitByPitch(unsigned int hitBatters);
    void PlayFoul(int catchable, int unk5, unsigned int ticks, int unk7);
    void PlayNearlyHitByPitch(unsigned int hitBatters);
    void PlayEndOfGame(int unk);
    void SetBatterHit();
    void EndPlay();
    void PlayCollision();
    void PlayFieldingError(int errors);
    void PlayRunScored();
    void PlayPickoffs(int throws);
    void PlayError(int kind);
    void PlaySteal();
    void PlayGreatCatch();
    void PlayGreatThrow();
    void StartBatter(cPlayer* batter);
    void PlayPoorRunner(cPlayer* runner);
    void PlayOut(int outs, int putOut, cPlayer* runner, int badCall, int unk8, unsigned int base, int unk10);
    void SetScore(int home, int away);
    void SetInning(unsigned int inning, unsigned int innings);
    void PlayContact();
    void PlayPitch();
    void ChooseChantForBatter();
    void ChooseChantForCatch(cPlayer* player);
    void FindStars();
    void SingWaitingChant();
    void PlayBallInPlay();
    void PlayHomeRunShow();
    void PlayDitty7();
    void PlayHomeRun();
    void StartHalfInning();
    void PlayInningBreak();
    void CallCrowdedFlyBall();
    void CallUnk8();
    void CallThrow(int base);
    void PlayThrowError();
    void PlayStarterRemoved(unsigned int runs);
    void PlayRelieverRemoved(unsigned int runs);
    void PlayHitAllowed(unsigned int hits);
    void PlayMoundVisit(int script);
    void PlayMoundVisitStart();
    void PlayEjectionStart();
    void PlayWarning();
    void PlayPickoffAttempt();
    void PlayDoublePlay();
    void PlayWildPitch();
    void PlayBadCall();
    void PlaySeventhInning();
    void CallDefense(const DefenseChange* change);

    static cAmbientAudioMixer* Find(unsigned int nameHash);
    static const char* GetClassName() { return "cAmbientAudioMixer"; }

private:
    // What each of the actions is done by.
    struct ActionInfo
    {
        int mAction;
        void (cAmbientAudioMixer::*mFunction)(int entry);
    };
    static const ActionInfo sActions[NUM_AMBIENT_ACTIONS];

    void ClearFielderCalls();
    void CallFielders();
    void CallOuts();
    void CallRunners();
    bool ChooseHeckle(int heckle);
    bool RollHeckle(int chance);
    bool ChooseGeneralHeckle(int heckle);
    bool ChooseChant(int chant);
    void ResetHeckleTimers();
    void ResetRallyTimer();
    void ResetVendorTimer();
    void HeckleBatter();
    void HecklePitcher();
    void PlayVendor();
    void PlayShortRally();
    void PlayRally();
    bool Delay(int action, int ticks, int side, cPlayer* batter);
    void EndChant();
    void FadeRally();
    void StopBatterDitty();
    void PlayBatterDitty();
    void ChoosePlayerChant(int withSecondType);
    void ChooseMvpChant(cPlayer* player);
    void ChooseChantForRunners();
    void ChooseChantAgainst();
    void ChooseOverratedChant(cPlayer* player);
    void ChooseTeamChant();
    void ChooseRivalChant(int outs, int putOut, cPlayer* player);
    void ChooseLarryChant(cPlayer* player);
    void SingChant(int always);
    void ChooseInningChant();
    int HasBothPlayers();
    int Unk800401AC();

    // The actions that can be delayed. Each is given the number of its entry in mDelays.
    void SingChantAction(int entry);
    void IntroduceBatter(int entry);
    void RetryChant(int entry);
    void PlayHalfInningMusic(int entry);
    void AnnounceGreatThrow(int entry);
    void AnnounceFoul(int entry);
    void AnnounceUnkE(int entry);
    void AnnounceCollision(int entry);
    void AnnounceError(int entry);
    void AnnounceHitBatter(int entry);
    void AnnouncePickoffs(int entry);
    void AnnounceStrikeout(int entry);
    void AnnounceRunScored(int entry);
    void AnnounceMoundVisit(int entry);
    void CallFlyBall(int entry);
    void CallFieldersAction(int entry);
    void PlayEjection(int entry);
    void Welcome(int entry);
    void PlaySeventhInningMusic(int entry);
    void AnnounceFinalScore(int entry);
    void AnnounceWinningPitcher(int entry);
    void AnnounceLosingPitcher(int entry);
    void AnnounceSavingPitcher(int entry);
    void SayGoodbye(int entry);
    void AnnounceUnkA(int entry);
    void ResetAction(int entry);

public:
    float mBatterFrequency;     // 0x004 seconds from one heckle to the next
    float mPitcherFrequency;    // 0x008
    int mNumOfHecklers;         // 0x00C
    int mNumOfVendors;          // 0x010
    float mVendorFreq;          // 0x014 in seconds
    int mGenericVendor;         // 0x018 in percent, as the next three
    int mDayVendor;             // 0x01C
    int mNightVendor;           // 0x020
    int mStadiumVendor;         // 0x024
    int mShortRally;            // 0x028 in percent
    float mInactivityRallyFreq; // 0x02C in seconds

private:
    AmbientDelay mDelays[NUM_AMBIENT_DELAYS]; // 0x030
    int mNumDelays;             // 0x0D0
    int mHecklerAngles[NUM_HECKLERS]; // 0x0D4 unknown use: random, from an eighth of a turn on
    int mBatterHeckleTicks;     // 0x0FC ticks to the next one, as the next three
    int mPitcherHeckleTicks;    // 0x100
    int mVendorTicks;           // 0x104
    int mRallyTicks;            // 0x108
    cTPScene* mScene;           // 0x10C
    int mActive;                // 0x110
    int mLead;                  // 0x114 the runs that the home team is ahead
    float mIntensity;           // 0x118 the part of the game that has been played
    int mHomeTeam;              // 0x11C the numbers that EA's tables of teams go by
    int mAwayTeam;              // 0x120
    int mBallparkTeam;          // 0x124 the team whose ballpark it is
    int mHomeTeamID;            // 0x128
    int mAwayTeamID;            // 0x12C
    cPlayer* mBatter;           // 0x130
    cPlayer* mPitcher;          // 0x134
    int mBattingSide;           // 0x138 a TeamSide
    int mRunnerOnFirst;         // 0x13C
    int mRunnerOnSecond;        // 0x140
    int mRunnerOnThird;         // 0x144
    int mFirstTaken;            // 0x148 the runners when the pitch was set up
    int mSecondTaken;           // 0x14C
    int mThirdTaken;            // 0x150
    int mFirstWasTaken;         // 0x154 the runners at the pitch before that
    int mSecondWasTaken;        // 0x158
    int mThirdWasTaken;         // 0x15C
    int mRunScored;             // 0x160
    unsigned int mTaunts;       // 0x164 heckles that name this batter
    int mContact;               // 0x168
    unsigned int mBatters;      // 0x16C batters of the half-inning
    unsigned int mOuts;         // 0x170
    int mLastChantInning;       // 0x174
    int mLastChantSide;         // 0x178
    float mLastChantTime;       // 0x17C in seconds
    int mLastChant;             // 0x180
    int mChant;                 // 0x184 the one to sing next, or -1
    int mChantsInGame;          // 0x188
    unsigned int mChants;       // 0x18C in the half-inning
    int mChantName;             // 0x190 the recording of the name in the chant
    int mHasStars;              // 0x194
    int mStarsChecked;          // 0x198
    int mHasBothPlayers;        // 0x19C
    int mTimeOfDay;             // 0x1A0
    int mStealAttempted;        // 0x1A4
    int mOutsOnLastPlay;        // 0x1A8
    int mOutsOnPlay;            // 0x1AC
    int mPickoffCalls;          // 0x1B0
    int mBatterHit;             // 0x1B4
    int mHomeStars[NUM_CHANT_STARS]; // 0x1B8 the players who are cheered as the most valuable
    int mAwayStars[NUM_CHANT_STARS]; // 0x1CC
    int mFielderCalls[NUM_FIELDER_CALLS]; // 0x1E0 the ones that this play has had
};

#endif
