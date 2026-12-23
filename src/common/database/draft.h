// draft.h: the drafts of a season: the yearly one of new players, the fantasy draft of the whole
// league and the draft of the staff. The file name and the names here are ours.
#ifndef DRAFT_H
#define DRAFT_H

#include "common/database/databasetablemanager.h"
#include "common/database/databasetuningstorage.h"
#include "common/database/namelist.h"
#include "common/database/picklist.h"
#include "common/database/pitches.h"
#include "common/database/playerposition.h"
#include "common/database/staff.h"

// The order the clubs pick in.
enum eDraftOrder {
    DRAFT_ORDER_LISTED,     // as the list of clubs has them
    DRAFT_ORDER_RANDOM,
    DRAFT_ORDER_USERS_FIRST // the users' clubs before the others
};

// What a place on a club's roster of 25 asks for in the fantasy draft.
enum eDraftNeed {
    DRAFT_NEED_CATCHER,
    DRAFT_NEED_FIRST_BASE,
    DRAFT_NEED_SECOND_BASE,
    DRAFT_NEED_SHORTSTOP,
    DRAFT_NEED_THIRD_BASE,
    DRAFT_NEED_OUTFIELDER,
    DRAFT_NEED_STARTER,
    DRAFT_NEED_RELIEVER,
    DRAFT_NEED_CORNER_INFIELDER,
    DRAFT_NEED_MIDDLE_INFIELDER,
    DRAFT_NEED_HITTER,
    DRAFT_NEED_PITCHER
};

// A club in the fantasy draft, and how many places of its roster are filled.
struct cDraftClub {
    cDraftClub() : mTeam(0), mNumFilled(0) {}

    unsigned int mTeam; // 0x0
    int mNumFilled;     // 0x4
};

// How a club fills its roster of 25 in the fantasy draft. The regulars have the first 14 places: eight
// fielders, five starters and a reliever.
class cDraftRoster : public cDraftClub {
public:
    enum { kNumPlaces = 25, kNumRegulars = 14, kNumRounds = 75 };

    int IsOf(unsigned int team) const { return mTeam == team; }
    void Start(unsigned int team);
    unsigned int ChoosePlayer(int unk);

private:
    int IsFor(unsigned int player, int place);
    int IsSideFor(unsigned int player, int place);
    int IsNeeded(unsigned int player, int need);
    int IsSideNeeded(unsigned int player, int need);
    int ChoosePlace();
    void FillFromPicks();

    int mIsFilled[kNumPlaces]; // 0x8
};

// Who the clubs pick in the fantasy draft.
class cDraftStrategy {
public:
    enum { kMaxTeams = 126 };

    cDraftStrategy() : mNumTeams(0) {}

    void Start();
    unsigned int ChoosePlayer(int unk);

private:
    cDraftRoster mTeams[kMaxTeams]; // 0x0000
    unsigned int mNumTeams;         // 0x3528
};

// What became of a player of the draft.
struct cDraftPick {
    unsigned int mPlayer; // 0x0
    unsigned int mTeam;   // 0x4 the team that picked him, or 0
    int mRound;           // 0x8
    int mIsSigned;        // 0xC
};

// The draft of new players, of the whole league (a fantasy draft) or of the staff.
class cPlayerDraft {
public:
    enum { kMaxPlayers = 3250, kMaxStaff = 446, kRoundsPerLevel = 25 };

    cPlayerDraft();
    virtual ~cPlayerDraft();

    // Players.
    void Prepare(int isLegends);
    void GeneratePlayers(int onlyReplace, int newPotential);
    void Start();
    void StartFantasyDraft(int order, int pickMode);
    int Pick(unsigned int player);
    void PickForTeam(int unk);
    int CheckPlayer(unsigned int player) const;
    int Sign(unsigned int player, float salary, int years, int level);
    unsigned int GetPick(int turn, int round) const;
    unsigned int GetTeam(int turn, int round) const;
    int IsPicked(unsigned int index) const;
    // Nobody is left, or the last round is over.
    int IsOver() const
    {
        return !mPicksLeft || (!mIsFantasy && mRound >= 10) || (mIsFantasy == 1 && mRound >= 95);
    }
    int IsPickSigned(int turn, int round) const;
    int IsUserTurn() const;
    // Nobody is left to pick, or the last round is over.
    int IsDone() const
    {
        return mPicksLeft == 0 || (mIsFantasy == 0 && mRound > 9) || (mIsFantasy == 1 && mRound > 94);
    }
    void PutUsersFirst();

    // Staff.
    void GenerateStaff(int seasonKind);
    void StartStaffDraft(int order, int pickMode);
    void AssignDynastyStaff();
    void DraftStaff();
    void FillUserStaff(int);
    void PutUsersFirstForStaff();

    cPlayerList<kMaxPlayers> mPlayers;  // 0x00000 who can be picked
    cTeamList<130> mTurns;              // 0x032E0 the clubs, in the order they pick
    cPickListOf<int, 40> mStaffTurns;   // 0x03500 the organizations, in the order they pick staff
    cPickListOf<int, kMaxStaff> mStaff; // 0x035B8 the staff who can be picked for a job
    cDraftPick mPicks[kMaxPlayers];     // 0x03CC8 for each of mPlayers
    int mRound;                         // 0x107E8
    int mPicksLeft;                     // 0x107EC
    int mIsFantasy;                     // 0x107F0 the whole league is drafted
    int mIsStaff;                       // 0x107F4 the staff is drafted
    int mPickMode;                      // 0x107F8 how many levels the user picks for in the fantasy
                                        //         draft, 0 for none
    int mStaffPickMode;                 // 0x107FC the same setting for the draft of the staff
    cDraftStrategy mStrategy;           // 0x10800

private:
    unsigned int ChoosePlayer();
    void ClearPicks();
    void ClearRound();
    void SetLevel(int level);
    void SetOrder();
    int AssignStaff(int field);
    int PickStaff(int field);
    int SignStaff(int field, unsigned int member);
};

// Finds the players who make room for the new ones of the yearly draft.
class cDraftPool {
public:
    cDraftPool(cPickList<int>* players, cDatabaseTableManager* manager);
    ~cDraftPool();

    void Fill();

private:
    enum { kMaxPlayers = 300, kMaxPitchers = 60, kMaxRows = 3250, kNumAges = 22, kFirstAge = 24, kLastAge = 45 };

    void LoadOdds();
    void RankPlayers();
    void TakeFrom(const cPickList<int>* players, int extraYears);
    int IsLeaving(int row, int extraYears, int isOldOnly);

    unsigned int mNumRows;                      // 0x0000 of the table of players
    int mDay;                                   // 0x0004
    float mOdds[kNumAges][5];                   // 0x0008 by age and stars
    int mIsTaken[kMaxRows];                     // 0x01C0 by row
    float mOveralls[kMaxRows];                  // 0x3488 by row
    float mBest[kNumAges][NUM_RATED_POSITIONS];  // 0x6750 the best overall of an age and position
    float mWorst[kNumAges][NUM_RATED_POSITIONS]; // 0x6C20
    cPickList<int>* mPlayers;                   // 0x70F0 those who go
    cDatabaseTableManager* mManager;            // 0x70F4
    cPlayerList<3250>* mFreeAgents;             // 0x70F8
    int mNumPitchers;                           // 0x70FC of those who go
    int mNumPlayers;                            // 0x7100
    int mNumHitters;                            // 0x7104
};

// The tables that players are made from.
class cPlayerGenTables {
public:
    cPlayerGenTables();

protected:
    cNameList mNames;                           // 0x00000
    RatingDistributionTable mPower;             // 0x0E294
    RatingDistributionTable mContact;           // 0x0EF1C
    RatingDistributionTable mBaserunning;       // 0x0FBA4
    RatingDistributionTable mFielding;          // 0x1082C
    RatingDistributionTable mMovement;          // 0x114B4
    RatingDistributionTable mStamina;           // 0x1213C
    RatingDistributionTable mControl;           // 0x12DC4
    BuntRatingTable mBunting;                   // 0x13A4C
    HitterTendencyTable mHitterTendencies;      // 0x13B44
    PickoffRatingTable mPickoff;                // 0x13C9C
    RatingSeriesTable mPlatePitching;           // 0x13D44
    RatingSeriesTable mDurability;              // 0x13D9C
    PlateDisciplineTable mPlateDiscipline;      // 0x13DF4
    EthnicityTable mEthnicities;                // 0x13F8C
    HairStyleTable mHairStyles;                 // 0x14084
    HeightTable mHeights;                       // 0x1412C
    WeightTable mWeights;                       // 0x14218
    BodyTypeTable mBodyTypes;                   // 0x14370
    SecondaryPositionTable mSecondaryPositions; // 0x147A0
    FastballVelocityTable mFastballSpeeds;      // 0x14AB8
    KnuckleballVelocityTable mKnuckleballSpeeds; // 0x14C00
    HotColdZoneTable mHotColdZones;             // 0x14C3C
    PositionStarTable mPositions;               // 0x14D04
};

// Makes up players.
class cPlayerGenerator : public cPlayerGenTables {
public:
    cPlayerGenerator();
    ~cPlayerGenerator() {}

    // Gives a player a new name and abilities, or makes one more when player is 0, and returns the key.
    unsigned int Generate(unsigned int player, int newPotential);

private:
    enum { kMaxPitchers = 1800, kNumPitches = 15 };

    // The odds that a pitcher throws a pitch, and whether the one being made throws it already.
    struct Pitch {
        float mOdds;
        int mIsUsed;
    };

    void ClearPitches();
    int PickRating(int stars, int group, const RatingDistributionTable* table);
    int PickRatingAtPosition(int stars, int position, const RatingDistributionTable* table);
    int PickSmallRating(int stars, int position, const RatingDistributionTable* table);
    float GetOddsLeft();
    int PickPitchSpeed(int pitch, int stars);
    int PickPitch();

    Pitch mPitches[kNumPitches]; // 0x14E5C by ePitch; the first one is the fastball
};

// What the database keeps of a member of the staff: eight bytes, from which it makes up the rest when
// the row is read. The bits without a name are random. The ratings are those of a stored manager, a
// hitting coach, a pitching coach and a scout, in that order below; a trainer has only the first one.
struct cStoredStaff {
    union {
        unsigned int mKey; // the database finds the row by the whole first word
        struct {
            unsigned char mBirthYear; // after the first year of the calendar
            unsigned int mSalary : 6; // in steps
            unsigned int mContractYears : 3;
            unsigned int mIsRealLife : 1;
            unsigned int : 4;
            unsigned int mRating : 7;
            unsigned int : 3;
        };
    };
    union {
        struct {
            unsigned int : 2;
            unsigned int mSecond : 7;
            unsigned int : 4;
            unsigned int mThird : 7;
            unsigned int : 2;
            unsigned int mFourth : 7;
            unsigned int : 3;
        } mCoach;
        struct {
            unsigned int mSecond : 7;
            unsigned int : 1;
            unsigned int mThird : 7;
            unsigned int : 1;
            unsigned int mFourth : 7;
            unsigned int : 1;
            unsigned int mFifth : 7;
            unsigned int : 1;
        } mPitchingCoach;
        struct {
            unsigned int : 1;
            unsigned int mSecond : 7;
            unsigned int : 1;
            unsigned int mThird : 7;
            unsigned int : 1;
            unsigned int mFourth : 7;
            unsigned int : 1;
            unsigned int mFifth : 7;
        } mScout;
    };
};

// Makes up members of the staff, with random ratings or, for a dynasty, with fixed ones.
class cStaffGenerator {
public:
    cStaffGenerator(cDatabaseTableManager* manager);
    ~cStaffGenerator() {}

    void CreateManager(int isForDynasty);
    void CreateHittingCoach(int isForDynasty);
    void CreatePitchingCoach(int isForDynasty);
    void CreateScout(int isForDynasty);
    void CreateTrainer(int isForDynasty);

private:
    enum { kDynastyRating = 68 };

    void MakeManager(cStoredStaff* row);
    void MakeHittingCoach(cStoredStaff* row);
    void MakePitchingCoach(cStoredStaff* row);
    void MakeScout(cStoredStaff* row);
    void MakeTrainer(cStoredStaff* row);
    void SetManagerRatings(cStoredStaff* row);
    void SetHittingCoachRatings(cStoredStaff* row);
    void SetPitchingCoachRatings(cStoredStaff* row);
    void SetScoutRatings(cStoredStaff* row);
    void SetTrainerRatings(cStoredStaff* row);
    void FillWithRandomBytes(void* row, int size);
    int ChooseBirthYear(int youngest, int oldest);
    int GetManagerSalary(const cStoredStaff* row);
    int GetHittingCoachSalary(const cStoredStaff* row);
    int GetPitchingCoachSalary(const cStoredStaff* row);
    int GetScoutSalary(const cStoredStaff* row);
    int GetTrainerSalary(const cStoredStaff* row);
    int ChooseSalary(int rating, int lowest, int highest);

    cDatabaseTableManager* mManager; // 0x0
    int mYear;                       // 0x4
};

#endif
