// crowd.h: the crowd in the stands: how it reacts to the plays, what the hecklers shout and what
// everyone sings. The names of the classes are ours.
#ifndef CROWD_H
#define CROWD_H

#include "common/audio/soundbank.h"
#include "gc/exception/gameglobals.h"

class cTPScene;

// How the crowd can react. EA's names, from gCrowdKinds; the CROWD_ prefix is ours.
enum
{
    CROWD_OH_BOO,
    CROWD_OH_CHEER,
    CROWD_OH_APPLAUSE,
    CROWD_OH,
    CROWD_BOO,
    CROWD_CHEER_APPLAUSE,
    CROWD_CHEER_SHORT_APPLAUSE,
    CROWD_CHEER,
    CROWD_APPLAUSE,
    CROWD_ANGRY,
    CROWD_ANTICIPATION,
    CROWD_NO_EVENT,
    NUM_CROWD_KINDS
};

// How loud the crowd reacts. The crowd database calls them low, med and high.
enum
{
    CROWD_LOW,
    CROWD_MED,
    CROWD_HIGH,
    NUM_CROWD_STRENGTHS
};

// How the people in the stands move.
enum
{
    CROWD_ANIM_IDLE,
    CROWD_ANIM_APPLAUD,
    CROWD_ANIM_CHEER,
    CROWD_ANIM_CHEER_HIGH
};

// The state of the game, which the crowd takes into account. The crowd database calls them earlyclose,
// lateclose, homebiglead and awaybiglead.
enum
{
    CROWD_EARLY_CLOSE,
    CROWD_LATE_CLOSE,
    CROWD_HOME_BIG_LEAD,
    CROWD_AWAY_BIG_LEAD,
    NUM_CROWD_SITUATIONS
};

// What a reaction does with its second sound. The crowd database calls them and, or and none.
enum
{
    CROWD_COMBINE_AND,
    CROWD_COMBINE_OR,
    CROWD_COMBINE_NONE,
    NUM_CROWD_COMBINES
};

// What the crowd does after one play: a sound with its chance in percent, and a second one that can
// follow it or stand in for it.
class CrowdReaction
{
public:
    void Set(unsigned char kind, unsigned char strength, unsigned char chance, unsigned char combine,
             unsigned char otherKind, unsigned char otherStrength, unsigned char otherChance)
    {
        mChance = chance;
        int sound = combine << 6;
        int level = (strength & 0xF) << 4;
        mSound = level | sound | kind;
        mOtherSound = otherStrength << 4 | otherKind;
        mOtherChance = otherChance;
    }

    unsigned int GetChance() const { return mChance; }
    int GetCombine() const { return mSound >> 6; }
    int GetStrength() const { return (mSound & 0x30) >> 4; }
    int GetKind() const { return mSound & 0xF; }
    unsigned int GetOtherChance() const { return mOtherChance; }
    int GetOtherStrength() const { return (mOtherSound & 0x30) >> 4; }
    int GetOtherKind() const { return mOtherSound & 0xF; }

    unsigned char mChance;
    unsigned char mSound; // The kind, the strength from bit 4 and the way to combine from bit 6.
    unsigned char mOtherChance;
    unsigned char mOtherSound;
};

// A line of the tables of the hecklers and the chants: when a shout can be heard, and how often.
struct CrowdShout
{
    signed char mEvent;
    signed char mMaxLead;
    signed char mMinLead;
    unsigned char mMaxIntensity;
    unsigned char mMinIntensity;
    unsigned char mChance;
};

// What the hecklers shout about, as the game counts them. The names after HECKLE_ are EA's: up to
// HECKLE_POOR_RUNNER from gHeckleNames, from HECKLE_FIELDING_ERROR on from the sounds that they play.
enum
{
    HECKLE_UMP_BAD_CALL_GENERIC,
    HECKLE_PITCH_UMP_BAD_CALL,
    HECKLE_HOME_PITCHER_BALL_NEG,
    HECKLE_HOME_BATTER_BALL_POS,
    HECKLE_HOME_BATTER_WALK,
    HECKLE_ROAD_BATTER_WALK,
    HECKLE_HOME_BATTER_BEAN,
    HECKLE_ROAD_BATTER_BEAN,
    HECKLE_HOME_BATTER_NEARLY_BEAN,
    HECKLE_ROAD_BATTER_NEARLY_BEAN,
    HECKLE_HOME_HOMERUN,
    HECKLE_ROAD_PLAYER_INJURED,
    HECKLE_INTENTIONAL_BALL_GENERIC,
    HECKLE_HOME_BATTER_INTENTIONAL_BALL,
    HECKLE_HOME_BATTER_INTENTIONAL_WALK,
    HECKLE_ROAD_BATTER_INTENTIONAL_WALK,
    HECKLE_HOME_BATTER_LOOKING_STRIKE,
    HECKLE_HOME_BATTER_SWINGING_STRIKE,
    HECKLE_ROAD_BATTER_SWINGING_STRIKE,
    HECKLE_HOME_BATTER_LOOKING_STRIKEOUT,
    HECKLE_ROAD_BATTER_LOOKING_STRIKEOUT,
    HECKLE_ROAD_BATTER_SWINGING_STRIKEOUT,
    HECKLE_ROAD_BATTER_STRIKEOUT,
    HECKLE_HOME_SUBBED_STARTER,
    HECKLE_ROAD_SUBBED_STARTER,
    HECKLE_HOME_SUBBED_STARTER_NEG,
    HECKLE_HOME_SUBBED_RELIEF,
    HECKLE_ROAD_SUBBED_RELIEF,
    HECKLE_HOME_ATTEMPT_STEAL,
    HECKLE_ROAD_ATTEMPT_STEAL,
    HECKLE_HOME_RUN_SCORED,
    HECKLE_ROAD_RUN_SCORED,
    HECKLE_HOME_SPECTACULAR_CATCH,
    HECKLE_HOME_SPECTACULAR_THROW,
    HECKLE_HOME_TEAM_JEERING,
    HECKLE_HOME_REACHED_BASE_GENERAL,
    HECKLE_HOME_REACHED_BASE_SPECIFIC,
    HECKLE_ROAD_TEAM_GENERAL_OUT,
    HECKLE_ROAD_PLAYER_GENERAL_OUT,
    HECKLE_POOR_FIELDING,
    HECKLE_POOR_HITTER,
    HECKLE_POOR_PITCHER,
    HECKLE_POOR_RUNNER,
    HECKLE_FIELDING_ERROR = 45,
    HECKLE_END_OF_GAME_NEG_GENERIC,
    HECKLE_END_OF_GAME_POS_GENERIC,
    HECKLE_HOME_PLYR_UMP_ARGUE,
    HECKLE_ROAD_PLYR_UMP_ARGUE,
    HECKLE_WILD_PITCH_ROAD,
    HECKLE_WILD_PITCH_HOME,
    HECKLE_ROAD_BATTER_LOOKING_STRIKE,
    HECKLE_ROAD_HOMERUN,
    HECKLE_HOME_PLAYER_INJURED,
    HECKLE_ROAD_BATTER_INTENTIONAL_BALL,
    HECKLE_MOUND_VISIT_HOME_NEG,
    HECKLE_MOUND_VISIT_HOME_POS,
    HECKLE_MOUND_VISIT_HOME_NEUTRAL,
    HECKLE_MOUND_VISIT_ROAD_NEG,
    HECKLE_MOUND_VISIT_ROAD_POS,
    HECKLE_MOUND_VISIT_ROAD_NEUTRAL,
    HECKLE_CHECK_SWING_HOME_POS,
    HECKLE_CHECK_SWING_HOME_NEG,
    HECKLE_CHECK_SWING_ROAD_POS,
    HECKLE_CHECK_SWING_ROAD_NEG,
    HECKLE_EJECTION_HOME,
    HECKLE_EJECTION_ROAD,
    HECKLE_WARNING_HOME,
    HECKLE_WARNING_ROAD,
    HECKLE_PICKOFF_ATTEMPT_HOMEBATTING,
    HECKLE_PICKOFF_ATTEMPT_ROADBATTING,
    HECKLE_DOUBLEPLAY_HOMEBATTING,
    HECKLE_DOUBLEPLAY_ROADBATTING,
    NUM_HECKLES
};

// What they shout while nothing happens. EA's names, from gGeneralHeckleNames, misspelling included.
enum
{
    GENERAL_HECKLE_HOME_BATTER_GENERAL,
    GENERAL_HECKLE_HOME_BATTER_SPECIFIC,
    GENERAL_HECKLE_HOME_PITCHER_GENERAL,
    GENERAL_HECKLE_HOME_PICTHER_SPECIFIC,
    GENERAL_HECKLE_ROAD_PLAYER_TAUNTING_SPECIFIC,
    NUM_GENERAL_HECKLES
};

// What the crowd sings. EA's names, from gChantNames; those of Anaheim, Atlanta, New York, Los Angeles
// and Arizona are only for games of these teams.
enum
{
    CHANT_HOME_TEAM_INTENSITY_1,
    CHANT_HOME_TEAM_INTENSITY_2,
    CHANT_HOME_PLAYER_TYPE_1_INTENSITY_1,
    CHANT_HOME_PLAYER_TYPE_1_INTENSITY_2,
    CHANT_HOME_PLAYER_TYPE_2_INTENSITY_1,
    CHANT_HOME_PLAYER_TYPE_2_INTENSITY_2,
    CHANT_HOME_PLAYER_MVP,
    CHANT_ROAD_TEAM_GOODBYE,
    CHANT_ROAD_PLAYER_OVERRATED,
    CHANT_HOME_TEAM_ANA_RALLY_MONKEY_1_INTENSITY_1,
    CHANT_HOME_TEAM_ANA_RALLY_MONKEY_1_INTENSITY_2,
    CHANT_HOME_TEAM_ANA_RALLY_MONKEY_2_INTENSITY_1,
    CHANT_HOME_TEAM_ANA_RALLY_MONKEY_2_INTENSITY_2,
    CHANT_HOME_TEAM_ATL_TOMAHAWK,
    CHANT_ROAD_PLAYER_NYM_LARRY_INTENSITY_1,
    CHANT_ROAD_PLAYER_NYM_LARRY_INTENSITY_2,
    CHANT_ROAD_TEAM_ANTI_LA_INTENSITY_1,
    CHANT_ROAD_TEAM_ANTI_LA_INTENSITY_2,
    CHANT_ROAD_TEAM_ANTI_ARI_INTENSITY_1,
    CHANT_ROAD_TEAM_ANTI_ARI_INTENSITY_2,
    NUM_CHANTS,
    CHANT_NONE = -1
};

// Makes the crowd react in one mode of the audio.
class CrowdPlayer
{
public:
    CrowdPlayer(int mode);
    virtual ~CrowdPlayer();
    virtual void Play(const CrowdReaction* reaction);

protected:
    int mMode;
    int mFlightTicks;
};

// The crowd of a baseball game: one function for each kind of play, which looks up the reaction in the
// crowd database.
class BaseballCrowd : public CrowdPlayer
{
public:
    BaseballCrowd();
    virtual ~BaseballCrowd();

    void PlayWalk(unsigned int side, unsigned int runners, int situation);
    void PlayBall(unsigned int side, unsigned int balls, unsigned int strikes, int situation);
    void PlayLookingStrike(unsigned int side, unsigned int balls, unsigned int strikes, int situation);
    void PlayLookingStrikeout(unsigned int side, unsigned int outs, int gameState, int situation);
    void PlaySwingingStrike(unsigned int side, unsigned int balls, unsigned int strikes, int situation);
    void PlaySwingingStrikeout(unsigned int side, unsigned int outs, int gameState, int situation);
    void PlayCatchOut(unsigned int side, unsigned int outs, int unk, int gameState, int situation);
    void PlayNewBatter(unsigned int side, unsigned int runners, int situation);
    void PlayLandFair(unsigned int side, int depth, int situation);
    void PlayLandFoul(unsigned int side, int hitType, int area, int obvious);
    void PlayHitContact(unsigned int side, int hitType, int depth, int catchable, int flightTicks,
                        int situation);
    void PlayFoulContact(unsigned int side, int hitType, int area, int obvious, int catchable, int flightTicks,
                         int situation);
    void PlayForceOut(unsigned int side, unsigned int outs, int unk, int gameState, int runScored,
                      int situation);
    void PlayRunScored(unsigned int side, int how, int tied, int lastPlay, int hasOuts, int situation);
    void PlayHitResult(unsigned int side, int base, unsigned int runners, int unk, int runs,
                       int situation);
    void PlayHomeRun(unsigned int side, unsigned int runs, int situation);
    void PlaySteal(unsigned int side, int unk, int situation);
    void PlayPickoffThrow(int side, unsigned int throws);
    void PlayCatch(int side, int situation);
    void StartExcited();
    void StopExcited();
    void StartAngry();
    void StopAngry();
    void StopWaiting();
    void PlayBalk(int side, int situation);
    void PlayHitByPitch(unsigned int side, int hit, int situation);

private:
    int mExcitedSlot;
    int mAngrySlot;
};

// How deep a hit goes. The crowd database calls them infield, shallow and deep.
enum
{
    CROWD_DEPTH_INFIELD,
    CROWD_DEPTH_SHALLOW,
    CROWD_DEPTH_DEEP,
    NUM_CROWD_DEPTHS
};

// The words of the crowd database stand for these numbers.
enum
{
    NUM_CROWD_SIDES = 2,
    NUM_CROWD_GAME_STATES = 10,
    NUM_CROWD_AREAS = 5,
    NUM_CROWD_HIT_TYPES = 5,
    NUM_CROWD_SCORING_PLAYS = 5,
    NUM_CROWD_RUN_COUNTS = 3,
    NUM_CROWD_BASES = 3,
    NUM_CROWD_HECKLES = 104,
    NUM_CROWD_GENERAL_HECKLES = 10,
    NUM_CROWD_CHANTS = 50
};

static const CrowdReaction gNoCrowdReaction = {0, 0, 0, 0};

// The tables of the crowd database, by the side at bat first.
struct CrowdCountTable
{
    void Clear()
    {
        for (int side = 0; side < NUM_CROWD_SIDES; ++side) {
            for (int i = 0; i < 4; ++i) {
                for (int j = 0; j < *gStrikesForOut; ++j) {
                    for (int k = 0; k < NUM_CROWD_SITUATIONS; ++k) {
                        mReactions[side][i][j][k] = gNoCrowdReaction;
                    }
                }
            }
        }
    }

    CrowdReaction mReactions[NUM_CROWD_SIDES][4][3][NUM_CROWD_SITUATIONS];
};

struct CrowdRunnersTable
{
    void Clear()
    {
        for (int side = 0; side < NUM_CROWD_SIDES; ++side) {
            for (int i = 0; i < 4; ++i) {
                for (int j = 0; j < NUM_CROWD_SITUATIONS; ++j) {
                    mReactions[side][i][j] = gNoCrowdReaction;
                }
            }
        }
    }

    CrowdReaction mReactions[NUM_CROWD_SIDES][4][NUM_CROWD_SITUATIONS];
};

struct CrowdStrikeoutTable
{
    void Clear()
    {
        for (int side = 0; side < NUM_CROWD_SIDES; ++side) {
            for (int i = 0; i < 4; ++i) {
                for (int j = 0; j < NUM_CROWD_GAME_STATES; ++j) {
                    for (int k = 0; k < NUM_CROWD_SITUATIONS; ++k) {
                        mReactions[side][i][j][k] = gNoCrowdReaction;
                    }
                }
            }
        }
    }

    CrowdReaction mReactions[NUM_CROWD_SIDES][4][NUM_CROWD_GAME_STATES][NUM_CROWD_SITUATIONS];
};

struct CrowdCatchOutTable
{
    void Clear()
    {
        for (int side = 0; side < NUM_CROWD_SIDES; ++side) {
            for (int i = 0; i < 4; ++i) {
                for (int j = 0; j < 2; ++j) {
                    for (int k = 0; k < NUM_CROWD_GAME_STATES; ++k) {
                        for (int l = 0; l < NUM_CROWD_SITUATIONS; ++l) {
                            mReactions[side][i][j][k][l] = gNoCrowdReaction;
                        }
                    }
                }
            }
        }
    }

    CrowdReaction mReactions[NUM_CROWD_SIDES][4][2][NUM_CROWD_GAME_STATES][NUM_CROWD_SITUATIONS];
};

struct CrowdLandFairTable
{
    void Clear()
    {
        for (int side = 0; side < NUM_CROWD_SIDES; ++side) {
            for (int i = 0; i < NUM_CROWD_DEPTHS; ++i) {
                for (int j = 0; j < NUM_CROWD_SITUATIONS; ++j) {
                    mReactions[side][i][j] = gNoCrowdReaction;
                }
            }
        }
    }

    CrowdReaction mReactions[NUM_CROWD_SIDES][NUM_CROWD_DEPTHS][NUM_CROWD_SITUATIONS];
};

struct CrowdLandFoulTable
{
    void Clear()
    {
        for (int side = 0; side < NUM_CROWD_SIDES; ++side) {
            for (int i = 0; i < NUM_CROWD_HIT_TYPES; ++i) {
                for (int j = 0; j < NUM_CROWD_AREAS; ++j) {
                    for (int k = 0; k < 2; ++k) {
                        mReactions[side][i][j][k] = gNoCrowdReaction;
                    }
                }
            }
        }
    }

    CrowdReaction mReactions[NUM_CROWD_SIDES][NUM_CROWD_HIT_TYPES][NUM_CROWD_AREAS][2];
};

struct CrowdHitContactTable
{
    void Clear()
    {
        for (int side = 0; side < NUM_CROWD_SIDES; ++side) {
            for (int i = 0; i < NUM_CROWD_HIT_TYPES; ++i) {
                for (int j = 0; j < NUM_CROWD_DEPTHS; ++j) {
                    for (int k = 0; k < 2; ++k) {
                        for (int l = 0; l < NUM_CROWD_SITUATIONS; ++l) {
                            mReactions[side][i][j][k][l] = gNoCrowdReaction;
                        }
                    }
                }
            }
        }
    }

    CrowdReaction mReactions[NUM_CROWD_SIDES][NUM_CROWD_HIT_TYPES][NUM_CROWD_DEPTHS]
                            [2][NUM_CROWD_SITUATIONS];
};

struct CrowdFoulContactTable
{
    void Clear()
    {
        for (int side = 0; side < NUM_CROWD_SIDES; ++side) {
            for (int i = 0; i < NUM_CROWD_HIT_TYPES; ++i) {
                for (int j = 0; j < NUM_CROWD_AREAS; ++j) {
                    for (int k = 0; k < 2; ++k) {
                        for (int l = 0; l < 2; ++l) {
                            for (int m = 0; m < NUM_CROWD_SITUATIONS; ++m) {
                                mReactions[side][i][j][k][l][m] = gNoCrowdReaction;
                            }
                        }
                    }
                }
            }
        }
    }

    CrowdReaction mReactions[NUM_CROWD_SIDES][NUM_CROWD_HIT_TYPES][NUM_CROWD_AREAS][2]
                            [2][NUM_CROWD_SITUATIONS];
};

struct CrowdRunScoredTable
{
    void Clear()
    {
        for (int side = 0; side < NUM_CROWD_SIDES; ++side) {
            for (int i = 0; i < NUM_CROWD_SCORING_PLAYS; ++i) {
                for (int j = 0; j < 2; ++j) {
                    for (int k = 0; k < 2; ++k) {
                        for (int l = 0; l < 2; ++l) {
                            for (int m = 0; m < NUM_CROWD_SITUATIONS; ++m) {
                                mReactions[side][i][j][k][l][m] = gNoCrowdReaction;
                            }
                        }
                    }
                }
            }
        }
    }

    CrowdReaction mReactions[NUM_CROWD_SIDES][NUM_CROWD_SCORING_PLAYS][2][2][2][NUM_CROWD_SITUATIONS];
};

struct CrowdForceOutTable
{
    void Clear()
    {
        for (int side = 0; side < NUM_CROWD_SIDES; ++side) {
            for (int i = 0; i < 4; ++i) {
                for (int j = 0; j < 2; ++j) {
                    for (int k = 0; k < NUM_CROWD_GAME_STATES; ++k) {
                        for (int l = 0; l < 2; ++l) {
                            for (int m = 0; m < NUM_CROWD_SITUATIONS; ++m) {
                                mReactions[side][i][j][k][l][m] = gNoCrowdReaction;
                            }
                        }
                    }
                }
            }
        }
    }

    CrowdReaction mReactions[NUM_CROWD_SIDES][4][2][NUM_CROWD_GAME_STATES][2][NUM_CROWD_SITUATIONS];
};

struct CrowdHitResultTable
{
    void Clear()
    {
        for (int side = 0; side < NUM_CROWD_SIDES; ++side) {
            for (int i = 0; i < NUM_CROWD_BASES; ++i) {
                for (int j = 0; j < 4; ++j) {
                    for (int k = 0; k < 2; ++k) {
                        for (int l = 0; l < NUM_CROWD_RUN_COUNTS; ++l) {
                            for (int m = 0; m < NUM_CROWD_SITUATIONS; ++m) {
                                mReactions[side][i][j][k][l][m] = gNoCrowdReaction;
                            }
                        }
                    }
                }
            }
        }
    }

    CrowdReaction mReactions[NUM_CROWD_SIDES][NUM_CROWD_BASES][4][2]
                            [NUM_CROWD_RUN_COUNTS][NUM_CROWD_SITUATIONS];
};

struct CrowdFlagTable
{
    void Clear()
    {
        for (int side = 0; side < NUM_CROWD_SIDES; ++side) {
            for (int i = 0; i < 2; ++i) {
                for (int j = 0; j < NUM_CROWD_SITUATIONS; ++j) {
                    mReactions[side][i][j] = gNoCrowdReaction;
                }
            }
        }
    }

    CrowdReaction mReactions[NUM_CROWD_SIDES][2][NUM_CROWD_SITUATIONS];
};

// What the hecklers and the fans can shout, and when.
struct CrowdHeckleTable
{
    CrowdShout mShouts[NUM_CROWD_HECKLES];
};

struct CrowdGeneralHeckleTable
{
    CrowdShout mShouts[NUM_CROWD_GENERAL_HECKLES];
};

struct CrowdChantTable
{
    CrowdShout mShouts[NUM_CROWD_CHANTS];
};

// Reads the crowd database: one table of comma-separated text for each kind of play.
class CrowdDatabaseReader
{
public:
    CrowdDatabaseReader();
    virtual ~CrowdDatabaseReader();

    void LoadHeckles(CrowdHeckleTable& shouts, const char* path);
    void LoadGeneralHeckles(CrowdGeneralHeckleTable& shouts, const char* path);
    void LoadChants(CrowdChantTable& shouts, const char* path);
    void LoadCountTable(CrowdCountTable& table, const char* path, int minBalls, int maxBalls,
                        int minStrikes, int maxStrikes);
    void LoadRunnersTable(CrowdRunnersTable& table, const char* path);
    void LoadStrikeoutTable(CrowdStrikeoutTable& table, const char* path, int minOuts, int maxOuts);
    void LoadCatchOutTable(CrowdCatchOutTable& table, const char* path, int minOuts, int maxOuts);
    void LoadLandFairTable(CrowdLandFairTable& table, const char* path);
    void LoadLandFoulTable(CrowdLandFoulTable& table, const char* path);
    void LoadHitContactTable(CrowdHitContactTable& table, const char* path);
    void LoadFoulContactTable(CrowdFoulContactTable& table, const char* path);
    void LoadRunScoredTable(CrowdRunScoredTable& table, const char* path);
    void LoadForceOutTable(CrowdForceOutTable& table, const char* path, int minOuts, int maxOuts);
    void LoadHitResultTable(CrowdHitResultTable& table, const char* path, int minRunners,
                            int maxRunners);
    void LoadHomeRunTable(CrowdRunnersTable& table, const char* path, int minRuns, int maxRuns);
    void LoadFlagTable(CrowdFlagTable& table, const char* path);

private:
    void ReadToken(const char** text, unsigned int* length);
    bool ReadInt(const char** text, unsigned int* length, int* value, int min, int max, char separator);
    bool ReadYesNo(int* value, const char** text, unsigned int* length);
    int ReadKind(const char** text, unsigned int* length);
    int ReadCombine(const char** text, unsigned int* length);
    bool ReadReaction(CrowdReaction* reaction, const char** text, unsigned int* length);
    int FindStrength();
    bool ReadSide(int* side, const char** text, unsigned int* length);
    bool ReadSituation(int* situation, const char** text, unsigned int* length);
    bool ReadDepth(int* depth, const char** text, unsigned int* length);
    bool ReadArea(int* area, const char** text, unsigned int* length);
    bool ReadHitType(int* hitType, const char** text, unsigned int* length);
    bool ReadScoringPlay(int* play, const char** text, unsigned int* length);
    bool ReadGameState(int* gameState, const char** text, unsigned int* length);
    bool ReadRunCount(int* runs, const char** text, unsigned int* length);
    bool ReadBase(int* base, const char** text, unsigned int* length);
    int ReadGeneralHeckle(const char** text, unsigned int* length, char separator);
    int ReadHeckle(const char** text, unsigned int* length, char separator);
    int ReadChant(const char** text, unsigned int* length, char separator);

    char mToken[128];
};

// The sounds of the crowd in the stands, and what the people there do.
class CrowdSounds
{
public:
    CrowdSounds();
    ~CrowdSounds();

    static CrowdSounds* Get();
    void Start();
    bool Load();
    void Destroy();
    int EnterMode(int mode);
    void LeaveMode(int mode);
    void Update();
    void StartNoise(int mode);
    void Unload();
    void Reload(int mode);
    void StopNoise(bool stopGameStart);
    void RaiseIntensity(float intensity);
    void SetIntensity(float intensity, bool apply);
    void SetTension(float tension);
    void UpdateReady();
    static void React(int kind, int strength, unsigned int flightTicks);
    static void Animate(int kind, int strength);
    static void SetAnimation(int animation, int seconds);
    void StopAnimation();
    static bool CanAnimate(int animation);
    CrowdPlayer* GetPlayer(int mode);
    bool CreatePlayer(int mode);
    void DestroyPlayer(int mode);
    void StartFullCount(int parm);
    void StopFullCount();
    void KeepExcited();
    void StopKeepExcited();
    void UpdateExcitement();
    int AddScene(cTPScene* scene);
    void RemoveScene(int index);
    void SetCrowdLevel(int crowdLevel);
    void UpdateEnabled();
    bool ChooseHeckle(int event, int lead, float intensity);
    bool RollHeckle(int chance);
    bool ChooseGeneralHeckle(int event, int lead, float intensity);
    bool ChooseChant(int event, int lead, float intensity);

    void Enable() { mEnabled = true; }

private:
    friend class BaseballCrowd;

    CrowdCountTable mBall;
    CrowdCountTable mLookingStrike;
    CrowdCountTable mSwingingStrike;
    CrowdRunnersTable mNewBatter;
    CrowdRunnersTable mWalk;
    CrowdStrikeoutTable mLookingStrikeout;
    CrowdStrikeoutTable mSwingingStrikeout;
    CrowdCatchOutTable mCatchOut;
    CrowdLandFairTable mLandFair;
    CrowdLandFoulTable mLandFoul;
    CrowdHitContactTable mHitContact;
    CrowdFoulContactTable mFoulContact;
    CrowdRunScoredTable mRunScored;
    CrowdForceOutTable mForceOut;
    CrowdHitResultTable mHitResult;
    CrowdRunnersTable mHomeRun;
    CrowdFlagTable mSteal;
    CrowdFlagTable mHitByPitch;
    CrowdHeckleTable mHeckles;
    CrowdGeneralHeckleTable mGeneralHeckles;
    CrowdChantTable mChants;
    bool mEnabled;                      // 0x5288
    int mModeStates[NUM_AUDIO_MODES];   // 0x528C
    int mState;                         // 0x52AC
    int mFadeDelay;                     // 0x52B0 updates left before the intensity goes down
    bool mLoaded;                       // 0x52B4
    int mNoiseSlot;                     // 0x52B8
    int mGameStartSlot;                 // 0x52BC
    int mIntensity;                     // 0x52C0 0 to 1000, as the next two
    int mTension;                       // 0x52C4
    int mBaseIntensity;                 // 0x52C8 what the intensity goes back to
    CrowdPlayer* mPlayers[NUM_AUDIO_MODES]; // 0x52CC
    int mFullCountSlot;                 // 0x52EC
    bool mKeepExcited;                  // 0x52F0
    bool mRollChants;                   // 0x52F4
    bool mRollHeckles;                  // 0x52F8
    int mNoiseMode;                     // 0x52FC
};

// What the game knows about one kind of reaction.
struct CrowdKindInfo
{
    const char* mName;
    int mSound;
    int mAnimation;
    int mSeconds[NUM_CROWD_STRENGTHS]; // How long the people move.
};

static const CrowdKindInfo gCrowdKinds[NUM_CROWD_KINDS] = {
    {"OH-BOO", SOUND_ohboos, CROWD_ANIM_IDLE, {0, 0, 0}},
    {"OH-CHEER", SOUND_ohcheers, CROWD_ANIM_CHEER, {6, 8, 10}},
    {"OH-APPLAUSE", SOUND_ohappls, CROWD_ANIM_APPLAUD, {4, 5, 7}},
    {"OH", SOUND_oh, CROWD_ANIM_IDLE, {0, 0, 0}},
    {"BOO", SOUND_boo, CROWD_ANIM_IDLE, {0, 0, 0}},
    {"CHEER-APPLAUSE", SOUND_cheerapls, CROWD_ANIM_CHEER, {6, 8, 12}},
    {"CHEER-SHORT-APPLAUSE", SOUND_cheerapplsSHORT, CROWD_ANIM_CHEER, {2, 2, 2}},
    {"CHEER", SOUND_cheer, CROWD_ANIM_CHEER, {5, 7, 9}},
    {"APPLAUSE", SOUND_applause, CROWD_ANIM_APPLAUD, {3, 4, 6}},
    {"ANGRY", SOUND_angry, CROWD_ANIM_IDLE, {0, 0, 0}},
    {"ANTICIPATION", SOUND_anticipation, CROWD_ANIM_IDLE, {0, 0, 0}},
    {"NO-EVENT", -1, CROWD_ANIM_IDLE, {0, 0, 0}},
};

// The words of the crowd database, in the order of the numbers they stand for.
extern const char* gCrowdYesName;
extern const char* gCrowdNoName;
extern const char* gCrowdSituationNames[NUM_CROWD_SITUATIONS];
extern const char* gCrowdSideNames[NUM_CROWD_SIDES];
extern const char* gCrowdCombineNames[NUM_CROWD_COMBINES];
extern const char* gCrowdGameStateNames[NUM_CROWD_GAME_STATES];
extern const char* gCrowdDepthNames[NUM_CROWD_DEPTHS];
extern const char* gCrowdAreaNames[NUM_CROWD_AREAS];
extern const char* gCrowdHitTypeNames[NUM_CROWD_HIT_TYPES];
extern const char* gCrowdStrengthNames[NUM_CROWD_STRENGTHS];
extern const char* gCrowdKindNames[NUM_CROWD_KINDS];
extern const char* gCrowdScoringPlayNames[NUM_CROWD_SCORING_PLAYS];
extern const char* gCrowdRunCountNames[NUM_CROWD_RUN_COUNTS];
extern const char* gCrowdBaseNames[NUM_CROWD_BASES];
extern const char* gHeckleNames[NUM_HECKLES]; // The last one is empty.
extern const char* gGeneralHeckleNames[NUM_GENERAL_HECKLES];
extern const char* gChantNames[NUM_CHANTS];

// The files of the crowd database.
extern const char* gCrowdNewBatterPath;
extern const char* gCrowdLookingStrikePath;
extern const char* gCrowdSwingingStrikePath;
extern const char* gCrowdLookingStrikeoutPath;
extern const char* gCrowdSwingingStrikeoutPath;
extern const char* gCrowdBallPath;
extern const char* gCrowdWalkPath;
extern const char* gCrowdFoulContactPath;
extern const char* gCrowdHitContactPath;
extern const char* gCrowdForceOutPath;
extern const char* gCrowdCatchOutPath;
extern const char* gCrowdLandFairPath;
extern const char* gCrowdLandFoulPath;
extern const char* gCrowdRunScoredPath;
extern const char* gCrowdHitResultPath;
extern const char* gCrowdHomeRunPath;
extern const char* gCrowdStealPath;
extern const char* gCrowdHitByPitchPath;
extern const char* gCrowdHecklesPath;
extern const char* gCrowdGeneralHecklesPath;
extern const char* gCrowdChantsPath;
extern const char* gCrowdDatabasePath;

extern CrowdSounds* gCrowdSounds;
extern bool gCrowdSoundsReady;
extern bool gRollChants;
extern bool gRollHeckles;

// What the people in the stands are doing, in every scene that shows them.
extern int gCrowdAnimation;
extern cTPScene* gCrowdScenes[2];
extern int gCrowdAnimationFrames; // Left before they sit down again.
extern int gLastCrowdStrength;
extern int gLastCrowdKind;
extern int gLastCrowdScene;    // The last entry in use of gCrowdScenes, or -1.
extern int gForcedCrowdAnimation; // One more than the animation, or 0.

#endif
