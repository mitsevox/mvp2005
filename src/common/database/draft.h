// draft.h: the drafts of a season: the yearly one of new players, the fantasy draft of the whole
// league and the draft of the staff. The file name and the names here are ours.
#ifndef DRAFT_H
#define DRAFT_H

#include "common/database/databasetablemanager.h"
#include "common/database/picklist.h"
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
    int IsPickSigned(int turn, int round) const;
    int IsUserTurn() const;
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

// Finds the players who make room for the new ones of the yearly draft. In progress.
class cDraftPool {
public:
    cDraftPool(cPickList<int>* players, cDatabaseTableManager* manager);
    ~cDraftPool();

    void Fill();

private:
    char mPad0000[0x7108];
};

// Makes up players. In progress.
class cPlayerGenerator {
public:
    cPlayerGenerator();
    ~cPlayerGenerator() {}

    // Gives a player a new name and abilities, or makes one more when player is 0, and returns the key.
    unsigned int Generate(unsigned int player, int newPotential);

private:
    char mPad00000[0x14ED4];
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
    cDatabaseTableManager* mManager; // 0x0
    int mYear;                       // 0x4
};

#endif
