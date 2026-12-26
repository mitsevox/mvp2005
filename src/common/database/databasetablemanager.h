#ifndef DATABASE_TABLE_MANAGER_H
#define DATABASE_TABLE_MANAGER_H

#include "common/database/databaseindex.h"
#include "common/database/playerposition.h"
#include "common/database/staff.h"
#include "gamelib/corelib/hashtable.h"

class DatabaseBufferTransfer;
class DatabaseNodeTreeOwner;
class DatabaseEmailInbox;
class cTeamRivals;
class cOwnerFinances;
class cOwnerStadium;
union DatabaseTreeAttachmentPayload;
class DatabasePairedRowArray;
class DatabaseQuantizedValueBank;
class cBackend;
class cGameSettings;
struct DatabaseStoredRow;
class cHighScores;
struct DatabaseStoredRows;
struct DatabaseLabelRows;
struct DatabaseLinkRow;
struct DatabaseLinkStore;
struct DatabaseCompactRow;
struct DatabaseCompactIndexRow;
struct DatabaseCompactRows;
struct DatabasePayloadStore;
struct DatabaseIndexedRowStore;
struct DatabaseScalarStore;

// Common descriptor owner for the lookup table. Derived descriptors own their row indexes.
class DatabaseTableDescriptor {
public:
    DatabaseTableDescriptor();
    virtual ~DatabaseTableDescriptor();
    virtual void ClearRows() = 0;
    virtual void ClearRow(unsigned int key) = 0;
    virtual int EraseRow(unsigned int key) = 0;
    virtual void CreateStorage() = 0;
    virtual void ReleaseStorage() = 0;
    // These do nothing for a table that has no text file or no second index.
    virtual void LoadFromText() {}
    virtual void PrepareSecondaryRows() {}
    virtual void ClearSecondaryRows() {}
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer) = 0;
    virtual unsigned int FindFreeKey(unsigned int firstKey, cHashTable* excluded);
    virtual bool HasKey(unsigned int key) const
    {
        int index;
        return GetLookup()->Find(index, key) != 0;
    }
    // The first number that is kept with a key, or -1: a row of the table.
    virtual int FindFirstValue(unsigned int key) const
    {
        int first;
        int second;
        GetLookup()->FindValues(first, second, key);
        return first;
    }
    // The rows of the table by their keys.
    cHashTable* GetLookup() const;
    int GetRowCount() const { return GetLookup() ? GetLookup()->GetCount() : 0; }
    void InsertKey(unsigned int key);
    // Both numbers that are kept with a key.
    void FindValues(int& first, int& second, unsigned int key) const
    {
        GetLookup()->FindValues(first, second, key);
    }

    cHashTable* mState;
};

// Comparison view of the native base followed by one concrete row-index pointer.
struct DatabaseIndexedDescriptorView {
    cHashTable* mState;
    const void* mDispatchTable;
    cDatabaseIndex* mIndex;
};

// Owns the primary and secondary indexes and their payload rows.
class DatabasePayloadDescriptor : public DatabaseTableDescriptor {
public:
    DatabasePayloadDescriptor();
    virtual ~DatabasePayloadDescriptor();
    virtual void ClearRows();
    virtual void ClearRow(unsigned int key);
    virtual int EraseRow(unsigned int key);
    virtual void CreateStorage();
    virtual void ReleaseStorage();
    virtual void LoadFromText();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

    cDatabaseIndex* mIndex;
    cDatabaseIndex* mSecondaryIndex;
    DatabasePayloadStore* mPayloadStore;
};

// Owns the primary lookup, paired indexes and indexed backing rows.
class DatabaseLookupDescriptor : public DatabaseTableDescriptor {
public:
    DatabaseLookupDescriptor();
    virtual ~DatabaseLookupDescriptor();
    virtual void ClearRows();
    virtual void ClearRow(unsigned int key);
    virtual int EraseRow(unsigned int key);
    virtual void CreateStorage();
    virtual void ReleaseStorage();
    virtual void LoadFromText();
    virtual void PrepareSecondaryRows();
    virtual void ClearSecondaryRows();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

    cDatabaseIndex* mIndex;
    DatabaseIndexedRowStore* mIndexedRows;
    cDatabaseIndex* mPairIndexes[2];
    cDatabaseIndex* mTailIndex;
};

class DatabaseCompactRowIndex;
class DatabaseTable1StorageIndex;
struct DatabaseTable1StorageRow;
class DatabaseTable2StorageIndex;
struct DatabaseTable2StorageRow;
class DatabaseTable3StorageIndex;
struct DatabaseTable3StorageRow;
class DatabaseTable4StorageIndex;
struct DatabaseTable4StorageRow;

class DatabaseTable0PrimaryDescriptor;

// Owns the hash and compact index for table 0's secondary storage.
class DatabaseTable0SecondaryDescriptor : public DatabaseTableDescriptor {
public:
    explicit DatabaseTable0SecondaryDescriptor(unsigned int capacity);
    virtual ~DatabaseTable0SecondaryDescriptor();
    virtual void ClearRows();
    virtual void ClearRow(unsigned int key);
    virtual int EraseRow(unsigned int key);
    virtual void CreateStorage();
    virtual void ReleaseStorage();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual void PopulateFromPrimary(const DatabaseTable0PrimaryDescriptor* source);
    DatabaseCompactIndexRow* InsertRow(unsigned int key, const DatabaseCompactIndexRow& source);

private:
    friend class DatabaseTable0PrimaryDescriptor;
    DatabaseCompactRowIndex* mIndex;
    unsigned int mRowCapacity;
};

class DatabaseTable1PrimaryDescriptor;

// Owns the hash and compact index for table 1's secondary storage.
class DatabaseTable1SecondaryDescriptor : public DatabaseTableDescriptor {
public:
    explicit DatabaseTable1SecondaryDescriptor(unsigned int capacity);
    virtual ~DatabaseTable1SecondaryDescriptor();
    virtual void ClearRows();
    virtual void ClearRow(unsigned int key);
    virtual int EraseRow(unsigned int key);
    virtual void CreateStorage();
    virtual void ReleaseStorage();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual void PopulateFromPrimary(const DatabaseTable1PrimaryDescriptor* source);
    DatabaseTable1StorageRow* InsertRow(unsigned int key, const DatabaseTable1StorageRow& source);

private:
    friend class DatabaseTable1PrimaryDescriptor;
    DatabaseTable1StorageIndex* mIndex;
    unsigned int mRowCapacity;
};

class DatabaseTable2PrimaryDescriptor;

// Owns the hash and compact index for table 2's secondary storage.
class DatabaseTable2SecondaryDescriptor : public DatabaseTableDescriptor {
public:
    explicit DatabaseTable2SecondaryDescriptor(unsigned int capacity);
    virtual ~DatabaseTable2SecondaryDescriptor();
    virtual void ClearRows();
    virtual void ClearRow(unsigned int key);
    virtual int EraseRow(unsigned int key);
    virtual void CreateStorage();
    virtual void ReleaseStorage();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual void PopulateFromPrimary(const DatabaseTable2PrimaryDescriptor* source);
    DatabaseTable2StorageRow* InsertRow(unsigned int key, const DatabaseTable2StorageRow& source);

private:
    friend class DatabaseTable2PrimaryDescriptor;
    DatabaseTable2StorageIndex* mIndex;
    unsigned int mRowCapacity;
};

class DatabaseTable3PrimaryDescriptor;

// Owns the hash and compact index for table 3's secondary storage.
class DatabaseTable3SecondaryDescriptor : public DatabaseTableDescriptor {
public:
    explicit DatabaseTable3SecondaryDescriptor(unsigned int capacity);
    virtual ~DatabaseTable3SecondaryDescriptor();
    virtual void ClearRows();
    virtual void ClearRow(unsigned int key);
    virtual int EraseRow(unsigned int key);
    virtual void CreateStorage();
    virtual void ReleaseStorage();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual void PopulateFromPrimary(const DatabaseTable3PrimaryDescriptor* source);
    DatabaseTable3StorageRow* InsertRow(unsigned int key, const DatabaseTable3StorageRow& source);

private:
    friend class DatabaseTable3PrimaryDescriptor;
    DatabaseTable3StorageIndex* mIndex;
    unsigned int mRowCapacity;
};

class DatabaseTable4PrimaryDescriptor;

// Owns the hash and compact index for table 4's secondary storage.
class DatabaseTable4SecondaryDescriptor : public DatabaseTableDescriptor {
public:
    explicit DatabaseTable4SecondaryDescriptor(unsigned int capacity);
    virtual ~DatabaseTable4SecondaryDescriptor();
    virtual void ClearRows();
    virtual void ClearRow(unsigned int key);
    virtual int EraseRow(unsigned int key);
    virtual void CreateStorage();
    virtual void ReleaseStorage();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual void PopulateFromPrimary(const DatabaseTable4PrimaryDescriptor* source);
    DatabaseTable4StorageRow* InsertRow(unsigned int key, const DatabaseTable4StorageRow& source);

private:
    friend class DatabaseTable4PrimaryDescriptor;
    DatabaseTable4StorageIndex* mIndex;
    unsigned int mRowCapacity;
};

// Primary named row storage for database table 0.
class DatabaseTable0PrimaryDescriptor : public DatabaseTableDescriptor {
public:
    DatabaseTable0PrimaryDescriptor(const char* sourceName, unsigned int rowCapacity);
    virtual ~DatabaseTable0PrimaryDescriptor();
    virtual void ClearRows();
    virtual void ClearRow(unsigned int key);
    virtual int EraseRow(unsigned int key);
    virtual void CreateStorage();
    virtual void ReleaseStorage();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual void ImportPrimaryRows(const DatabaseTable0PrimaryDescriptor* source);
    virtual void LoadFromText();
    virtual void ImportSecondaryRows(const DatabaseTable0SecondaryDescriptor* source);
    virtual void ImportSelectedRows(const DatabaseTable0PrimaryDescriptor* source);

    cDatabaseIndex* mIndex;

private:
    unsigned int mRowCapacity;
    char mSourceName[16]; // The view reaches the descriptor end. The native string capacity is unresolved.
};

// Primary named row storage for database table 1.
class DatabaseTable1PrimaryDescriptor : public DatabaseTableDescriptor {
public:
    DatabaseTable1PrimaryDescriptor(const char* sourceName, unsigned int rowCapacity);
    virtual ~DatabaseTable1PrimaryDescriptor();
    virtual void ClearRows();
    virtual void ClearRow(unsigned int key);
    virtual int EraseRow(unsigned int key);
    virtual void CreateStorage();
    virtual void ReleaseStorage();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual void ImportSecondaryRows(const DatabaseTable1SecondaryDescriptor* source);

    cDatabaseIndex* mIndex;

private:
    unsigned int mRowCapacity;
    char mSourceName[16]; // The view reaches the descriptor end. The native string capacity is unresolved.
};

// Primary named row storage for database table 2.
class DatabaseTable2PrimaryDescriptor : public DatabaseTableDescriptor {
public:
    DatabaseTable2PrimaryDescriptor(const char* sourceName, unsigned int rowCapacity);
    virtual ~DatabaseTable2PrimaryDescriptor();
    virtual void ClearRows();
    virtual void ClearRow(unsigned int key);
    virtual int EraseRow(unsigned int key);
    virtual void CreateStorage();
    virtual void ReleaseStorage();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual void ImportSecondaryRows(const DatabaseTable2SecondaryDescriptor* source);

    cDatabaseIndex* mIndex;

private:
    unsigned int mRowCapacity;
    char mSourceName[16]; // The view reaches the descriptor end. The native string capacity is unresolved.
};

// Primary named row storage for database table 3.
class DatabaseTable3PrimaryDescriptor : public DatabaseTableDescriptor {
public:
    DatabaseTable3PrimaryDescriptor(const char* sourceName, unsigned int rowCapacity);
    virtual ~DatabaseTable3PrimaryDescriptor();
    virtual void ClearRows();
    virtual void ClearRow(unsigned int key);
    virtual int EraseRow(unsigned int key);
    virtual void CreateStorage();
    virtual void ReleaseStorage();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual void ImportSecondaryRows(const DatabaseTable3SecondaryDescriptor* source);

    cDatabaseIndex* mIndex;

private:
    unsigned int mRowCapacity;
    char mSourceName[16]; // The view reaches the descriptor end. The native string capacity is unresolved.
};

// Primary named row storage for database table 4.
class DatabaseTable4PrimaryDescriptor : public DatabaseTableDescriptor {
public:
    DatabaseTable4PrimaryDescriptor(const char* sourceName, unsigned int rowCapacity);
    virtual ~DatabaseTable4PrimaryDescriptor();
    virtual void ClearRows();
    virtual void ClearRow(unsigned int key);
    virtual int EraseRow(unsigned int key);
    virtual void CreateStorage();
    virtual void ReleaseStorage();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);
    virtual void ImportSecondaryRows(const DatabaseTable4SecondaryDescriptor* source);

    cDatabaseIndex* mIndex;

private:
    unsigned int mRowCapacity;
    char mSourceName[16]; // The view reaches the descriptor end. The native string capacity is unresolved.
};

// One index of a player's statistics as a whole, and one for each hand of the opponent.
struct DatabaseIndexGroup {
    cDatabaseIndex* mIndex;
    cDatabaseIndex* mSubindexes[2];
};

// In progress. Owns the auxiliary indexes and their key table.
class DatabaseAuxiliaryDescriptor : public DatabaseTableDescriptor {
public:
    DatabaseAuxiliaryDescriptor();
    virtual ~DatabaseAuxiliaryDescriptor();
    virtual void ClearRows();
    virtual void ClearRow(unsigned int key);
    virtual int EraseRow(unsigned int key);
    virtual void CreateStorage();
    virtual void ReleaseStorage();
    virtual void LoadFromText();
    virtual void PrepareSecondaryRows();
    virtual void ClearSecondaryRows();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

    cDatabaseIndex* mIndex;
    cDatabaseIndex* mSecondaryIndexes[2];
    DatabaseIndexGroup mGroups[2];
    cDatabaseIndex* mSlots[5];
    cDatabaseIndex* mTailIndex;
};

// What a player is paid, for how long, and the place on the team he is promised.
struct cContract {
    float mSalary; // 0x0
    unsigned int mYears; // 0x4
    int mRole;     // 0x8
};

// What comes of offering somebody a job.
enum eHiringResult {
    HIRING_DONE,
    HIRING_JOB_TAKEN = 2
};

// What comes of offering a player a contract.
enum eSigningResult {
    SIGNING_DONE,
    SIGNING_TOO_EXPENSIVE,
    SIGNING_ROSTER_FULL
};

// What ResetPlayerConditions puts right.
enum {
    RESET_FRESHNESS = 1,
    RESET_INJURIES = 2
};

class cDatabaseTableManager;

// The teams of all levels, the all-star and other special ones included.
enum { NUM_TEAMS = 124 };

// The clubs' rivals: each club's key with those of its three rivals.
class cTeamRivals {
public:
    cTeamRivals(cDatabaseTableManager* database);
    virtual ~cTeamRivals();

    unsigned int GetRival(unsigned int team, unsigned int rival) const;
    unsigned int GetRivalAt(int index, unsigned int rival) const;
    int IsRival(unsigned int team, unsigned int opponent) const;

private:
    enum { kNumRivals = 3 };

    struct Row {
        unsigned int mTeam;
        unsigned int mRivals[kNumRivals];
    };

    Row mTeams[NUM_TEAMS]; // 0x000
};

// The game's database: the players, teams, organizations, staff, schedules and profiles, each in a
// table or a list of its own, and what the game asks about them. In progress.
class cDatabaseTableManager {
public:
    cDatabaseTableManager();
    virtual ~cDatabaseTableManager();
    // Makes the one database of the game, and deletes it.
    static void Create();
    static void Destroy();

    // A player's statistics, by ID or by row: batting, batting against one hand (2 for both),
    // the averages of that, and the same for a pitcher. The set is a level's (GetStatSetLevel).
    int GetBattingStat(int stat, unsigned int playerID, int set) const;
    int GetBattingStatByRow(int stat, unsigned int row, int set) const;
    int GetBattingSplitStat(int stat, unsigned int playerID, int set, int split) const;
    int GetBattingSplitStatByRow(int stat, unsigned int row, int set, int split) const;
    float GetBattingAverage(int average, unsigned int playerID, int set, int split) const;
    int GetPitchingStat(int stat, unsigned int playerID, int set) const;
    int GetPitchingStatByRow(int stat, unsigned int row, int set) const;
    float GetPitchingAverage(int average, unsigned int playerID, int set) const;
    int GetPitchingSplitStat(int stat, unsigned int playerID, int set, int split) const;
    int GetPitchingSplitStatByRow(int stat, unsigned int row, int set, int split) const;
    float GetPitchingSplitAverage(int average, unsigned int playerID, int set, int split) const;
    // The year of the season, and whether the tree of careers can answer for a split.
    int GetYear() const;
    int HasCareerSplit(int split) const;

    // The rosters as the disc has them, and the tables of the staff while the menus need them.
    void LoadRosters();
    void AssignAudioIDs();
    void OpenStaffTables();
    void CloseStaffTables();

    // A team's organization, whether that is in use, the level of play, and the team of a player.
    unsigned int GetOrganization(unsigned int teamID) const;
    bool IsTeamActive(unsigned int teamID) const;
    int GetTeamLevel(unsigned int teamID) const;
    unsigned int GetPlayerTeam(unsigned int playerID) const;

    // Puts the players a profile has unlocked on the rosters, and takes the others off.
    void UpdateUnlockedPlayers(int profile);
    void UpdateUnlockedPlayer(int profile, int player);

    void CarryOutTrade(const DatabaseLinkRow* trade);
    unsigned int AddPlayer(const char* firstName, const char* lastName, int position, int secondPosition);
    int GetPlayerPosition(unsigned int playerID) const;

    void LoadSchedule(int level);
    void RecordGame(cBackend* game);
    void RecordMiniGameAward(cBackend* game);

    // A team's games won (above 0) or lost (below 0) in a row, and its totals.
    int GetStreak(unsigned int teamID) const;
    int GetTeamRuns(unsigned int teamID) const;
    int GetTeamRunsAllowed(unsigned int teamID) const;
    float GetTeamBattingAverage(unsigned int teamID, int set) const;
    int GetTeamHomeRuns(unsigned int teamID, int set) const;
    int GetTeamSteals(unsigned int teamID, int set) const;
    int GetTeamErrors(unsigned int teamID, int set) const;
    float GetTeamFieldingAverage(unsigned int teamID, int set) const;
    int GetTeamStrikeouts(unsigned int teamID, int set) const;
    int GetTeamSaves(unsigned int teamID, int set) const;
    int GetTeamCompleteGames(unsigned int teamID, int set) const;
    int GetTeamShutouts(unsigned int teamID, int set) const;
    float GetTeamEarnedRunAverage(unsigned int teamID, int set) const;

    // Copies the tables that spring training changes, and drops the copies.
    void PrepareSecondaryRows();
    void ClearSecondaryRows();

    // One field of a player's batting table against one hand.
    int ReadBattingSplit(int stat, unsigned int playerID, int set, int split) const
    {
        cDatabaseIndex* index = mAuxiliaryTable.mGroups[set].mSubindexes[split];
        return index->ReadInt(stat, index->FindIndexOrDefault(playerID));
    }
    float ReadBattingSplitAverage(int average, unsigned int playerID, int set, int split) const
    {
        cDatabaseIndex* index = mAuxiliaryTable.mGroups[set].mSubindexes[split];
        return index->ReadFloat(average, index->FindIndexOrDefault(playerID));
    }
    // One field of a player's pitching table against one hand.
    int ReadPitchingSplit(int stat, unsigned int playerID, int set, int split) const
    {
        cDatabaseIndex* index = mExtendedTable.mGroups[set].mSubindexes[split];
        return index->ReadInt(stat, index->FindIndexOrDefault(playerID));
    }
    float ReadPitchingSplitAverage(int average, unsigned int playerID, int set, int split) const
    {
        cDatabaseIndex* index = mExtendedTable.mGroups[set].mSubindexes[split];
        return index->ReadFloat(average, index->FindIndexOrDefault(playerID));
    }
    // A player of the team, other than one, with a jersey number (0 for nobody), and the free number
    // closest to one. The last gives a player who has just joined a team another number when his
    // own is taken.
    unsigned int FindPlayerByNumber(unsigned int teamID, unsigned int exceptPlayer, int number) const;
    int FindFreeNumber(unsigned int teamID, int number) const;
    void FixJerseyNumber(unsigned int teamID, unsigned int playerID);
    int IsNumberTaken(unsigned int teamID, int number) const
    {
        return FindPlayerByNumber(teamID, 0, number) != 0;
    }
    // The row of a player, of a pitcher (-1 for a player who is none) and of a team.
    int GetPlayerRow(unsigned int playerID) const;
    int GetPitcherRow(unsigned int playerID) const;
    int GetTeamRow(unsigned int teamID) const;
    void AddTeamPlayer(unsigned int teamID, unsigned int playerID);
    // Whether a player, or a pitcher, is in the database.
    bool HasPlayer(unsigned int playerID) const { return mAuxiliaryTable.HasKey(playerID); }
    bool HasPitcher(unsigned int playerID) const { return mExtendedTable.HasKey(playerID); }
    // How good a team is at bat, on the mound, in the field and on the bases.
    void GetTeamStrengths(unsigned int teamID, float* hitting, float* pitching, float* fielding,
                          float* speed) const;
    // The clubs in the database, and the player at a place on a club's roster.
    unsigned int CountTeams() const
    {
        if (mKeyLookupTable.GetLookup())
            return mKeyLookupTable.GetLookup()->GetCount();
        return 0;
    }
    unsigned int GetTeamPlayer(unsigned int teamID, unsigned char place) const;

    // The average rating of a manager, a coach, a scout or a trainer (staff.h).
    int GetStaffRating(int kind, unsigned int staff) const;

    // How many pitchers and hitters a team, or a whole organization, has who can play, and how many
    // who are hurt.
    void CountHealthyPlayers(unsigned int teamID, int* hurtPitchers, int* pitchers, int* hurtHitters,
                             int* hitters) const;
    void CountOrganizationPlayers(unsigned int organization, int* hurtPitchers, int* pitchers, int* hurtHitters,
                                  int* hitters) const;
    int CountPitchers(unsigned int teamID) const;
    int CanLosePlayer(unsigned int teamID) const;

    // Which saved lineup a team uses for a game (cInGameLineup::mType).
    int GetLineupType(int league, int pitcherHand, int designatedHitterRule) const;
    void GetGameLineupTypes(unsigned int awayTeam, unsigned int homeTeam, int designatedHitterRule,
                            int* awayLineup, int* homeLineup) const;

    // Contracts. A player asks for one, and has another in mind as the least he takes.
    int SignPlayer(unsigned int playerID, unsigned int organization, const cContract* contract,
                   const cContract* demand, const cContract* lowest, int level);
    int SignPlayerWithTeam(unsigned int playerID, unsigned int teamID, const cContract* contract,
                           const cContract* demand, const cContract* lowest);
    int ExtendContract(unsigned int playerID, const cContract* contract, const cContract* demand,
                       const cContract* lowest);
    void ReleasePlayer(unsigned int playerID, unsigned int teamID);
    void SetContractAdjustments(unsigned int playerID, const cContract* contract, const cContract* demand,
                                const cContract* lowest);

    // Money. Salaries and an organization's money are kept in steps; these turn them into money and
    // back.
    float GetSalary(int steps) const;
    float GetMaximumSalary() const;
    int GetSalarySteps(float salary) const;
    float GetStaffSalary(int steps) const;
    int GetStaffSalarySteps(float salary) const;
    // The people beside the players (staff.h): who works where, and the jobs they get and lose.
    unsigned int GetStaffOrganization(int kind, unsigned int staff, eStaffPosition* position) const;
    int RemoveStaff(int kind, unsigned int staff);
    void RemoveFromOrganizations(int kind, unsigned int staff);
    void RemoveAllStaff();
    int HireStaff(unsigned int staff, unsigned int organization, int position, const cStaffOffer* contract,
                  const cStaffOffer* demand, const cStaffOffer* lowest);
    int ExtendStaffContract(unsigned int staff, int position, const cStaffOffer* contract,
                            const cStaffOffer* demand, const cStaffOffer* lowest, unsigned int organization);
    void ReleaseStaff(unsigned int staff, unsigned int organization);
    void DropLostPlayers(unsigned int organization);
    unsigned int CountTeamRows() const;
    // The least a player earns, and what one step of a salary, of a staff salary and of a club's money is
    // worth.
    float GetSalaryBase() const { return mSalaryBase; }
    float GetSalaryStep() const { return mSalaryStep; }
    float GetStaffSalaryBase() const { return mStaffSalaryBase; }
    float GetStaffSalaryStep() const { return mStaffSalaryStep; }
    float GetMoneyStep() const { return mMoneyStep; }
    float GetMoney(int steps) const;
    int GetMoneySteps(float money) const;
    // What an organization can spend, what it pays, and what is left.
    float GetBudget(unsigned int organization) const;
    float GetPenalty(unsigned int organization, int year) const;
    float GetStaffPayroll(unsigned int organization) const;
    float GetPlayerPayroll(unsigned int organization) const;
    float GetPayroll(unsigned int organization) const;
    float GetMoneyLeft(unsigned int organization) const;

    void ClearPlayerRow(unsigned int playerID);
    void ClearPitcherRow(unsigned int playerID);
    int IsPitcher(unsigned int playerID) const;

    // How fresh a player is, and what is left of a rating when he is tired.
    void ResetPlayerConditions(int conditions);
    void ResetPitcherEnergy(int);
    int GetFreshness(unsigned int playerID) const;
    int GetFreshnessByRow(unsigned int row) const;
    int GetTiredRating(int rating, unsigned int playerID, int value) const;
    int GetTiredHandRating(int rating, unsigned int playerID, int value) const;
    int GetTiredRatingByRow(int rating, unsigned int row, int value) const;
    int GetTiredHandRatingByRow(int rating, unsigned int row, int value) const;
    int TireBatting(int value, unsigned int row) const;
    int TireFielding(int value, unsigned int row) const;

    void SetBankValue(unsigned int column, unsigned int entry, float value);
    float GetBankValue(unsigned int column, unsigned int entry) const;

    // The profile of the user with a controller, or -1.
    int GetControllerProfile(int controller) const;
    void SetControllerProfile(int controller, int profile);
    void SaveHighScores();
    // The settings of the game being set up.
    cGameSettings* GetSavedGameOptions();
    // Writes the chosen sections to a buffer, or reads them back, as the transfer decides.
    unsigned int TransferSections(char* buffer, unsigned int size, unsigned int sections,
                                  int copySections, DatabaseBufferTransfer& transfer);
    unsigned int GetTransferSize(unsigned int sections) const;
    void ReloadTreeArchive();
    void ImportPrimaryTableStorage();
    void PopulateSecondaryTableStorage();
    char* AllocateTransferScratch(unsigned int* size, unsigned int sections);
    int FindStoredSelectionSlot(int row) const;
    int HasFirstLinkListWord(unsigned int word) const;
    unsigned short* ReadLookupWideTextByKey(int field, unsigned int key, unsigned short* output) const;
    void SetSelectedStoredRow(int row);
    void SetStoredReplacementRow(int row);
    int GetStoredReplacementRow() const;
    int ReadAuxiliarySlotIntByRow(int field, unsigned int row, int slot) const;
    void WriteExtendedGroupSubindexIntByRow(int field, unsigned int row, int group, int subindex, int value);

    unsigned int InsertTable0StorageRow(unsigned int firstKey, const DatabaseCompactIndexRow* row);
    unsigned int InsertTable1StorageRow(unsigned int firstKey, const void* row);
    unsigned int InsertTable2StorageRow(unsigned int firstKey, const void* row);
    unsigned int InsertTable3StorageRow(unsigned int firstKey, const void* row);
    unsigned int InsertTable4StorageRow(unsigned int firstKey, const void* row);
    unsigned int CountRows(int table) const;
    unsigned int GetRowKey(int table, int row) const;
    unsigned int CountTable0SecondaryRows() const;
    unsigned int CountTable1SecondaryRows() const;
    unsigned int CountTable2SecondaryRows() const;
    unsigned int CountTable3SecondaryRows() const;
    unsigned int CountTable4SecondaryRows() const;
    unsigned int CountAuxiliaryTableRows() const;
    unsigned int CountExtendedTableRows() const;
    bool HasAuxiliaryKey(unsigned int key) const;
    bool HasExtendedKey(unsigned int key) const;
    int FindExtendedRowOrDefault(unsigned int key) const;
    float GetAuxiliarySecondaryNormalizedFieldByRow(int field, unsigned int row, int secondary) const;
    int ReadAuxiliarySecondaryIntByRow(int field, unsigned int row, int secondary) const;
    int IsDisabledPlayer(unsigned int teamID, unsigned int list, unsigned int playerID) const;
    void MergeTreeAttachmentKind1(int key, int attachmentKey, int relatedKey, const DatabaseTreeAttachmentPayload& payload);
    void MergeTreeAttachmentKind2(int key, int attachmentKey, int relatedKey, const DatabaseTreeAttachmentPayload& payload);
    DatabaseNodeTreeOwner* GetNodeTree() const { return mNodeTreeOwner; }

    unsigned int FindAuxiliaryKeyBySecondValue(int value) const;
    unsigned int FindAuxiliaryKeyByFirstValue(int value) const;
    unsigned int FindExtendedKeyBySecondValue(int value) const;
    unsigned int FindLookupKeyByFirstValue(int value) const;
    unsigned int FindLookupKeyBySecondValue(int value) const;
    float GetAuxiliaryNormalizedFieldByKey(int field, unsigned int key) const;
    float GetAuxiliaryNormalizedFieldByRow(int field, unsigned int row) const;
    int GetAuxiliaryFieldMaximum(int field) const;
    int GetAuxiliaryFieldMinimum(int field) const;
    float GetExtendedNormalizedFieldByKey(int field, unsigned int key) const;
    float GetExtendedNormalizedFieldByRow(int field, unsigned int row) const;
    int GetExtendedFieldMaximum(int field) const;
    int GetExtendedFieldMinimum(int field) const;
    int ReadAuxiliaryIntByKey(int field, unsigned int key) const;
    char* ReadAuxiliaryTextByKey(int field, unsigned int key, char* output) const;
    void WriteAuxiliaryIntByKey(int field, unsigned int key, int value);
    float ReadAuxiliaryFloatByKey(int field, unsigned int key) const;
    int ReadTable0IntByKey(int field, unsigned int key) const;
    char* ReadTable0TextByKey(int field, unsigned int key, char* output) const;
    void WriteTable0IntByKey(int field, unsigned int key, int value);
    void WriteTable0IntByRow(int field, unsigned int row, int value);
    int ReadTable1IntByKey(int field, unsigned int key) const;
    char* ReadTable1TextByKey(int field, unsigned int key, char* output) const;
    void WriteTable1IntByKey(int field, unsigned int key, int value);
    void WriteTable1IntByRow(int field, unsigned int row, int value);
    int ReadTable2IntByKey(int field, unsigned int key) const;
    char* ReadTable2TextByKey(int field, unsigned int key, char* output) const;
    void WriteTable2IntByKey(int field, unsigned int key, int value);
    void WriteTable2IntByRow(int field, unsigned int row, int value);
    int ReadTable3IntByKey(int field, unsigned int key) const;
    char* ReadTable3TextByKey(int field, unsigned int key, char* output) const;
    void WriteTable3IntByKey(int field, unsigned int key, int value);
    void WriteTable3IntByRow(int field, unsigned int row, int value);
    int ReadTable4IntByKey(int field, unsigned int key) const;
    char* ReadTable4TextByKey(int field, unsigned int key, char* output) const;
    void WriteTable4IntByKey(int field, unsigned int key, int value);
    void WriteTable4IntByRow(int field, unsigned int row, int value);

    int ReadAuxiliaryIntByRow(int field, unsigned int row) const;
    char* ReadAuxiliaryTextByRow(int field, unsigned int row, char* output) const;
    void WriteAuxiliaryIntByRow(int field, unsigned int row, int value);
    int ReadExtendedIntByKey(int field, unsigned int key) const;
    float ReadExtendedFloatByKey(int field, unsigned int key) const;
    void WriteExtendedIntByKey(int field, unsigned int key, int value);
    int ReadExtendedIntByRow(int field, unsigned int row) const;
    void WriteExtendedIntByRow(int field, unsigned int row, int value);
    float GetAuxiliarySecondaryNormalizedFieldByKey(int field, unsigned int key, int secondary) const;
    int ReadAuxiliarySecondaryIntByKey(int field, unsigned int key, int secondary) const;
    void WriteAuxiliarySecondaryIntByKey(int field, unsigned int key, int secondary, int value);
    int GetAuxiliarySecondaryFieldMaximum(int field) const;
    int GetAuxiliarySecondaryFieldMinimum(int field) const;
    int ReadAuxiliaryTailIntByKey(int field, unsigned int key) const;
    float ReadAuxiliaryTailFloatByKey(int field, unsigned int key) const;
    void WriteAuxiliaryTailIntByKey(int field, unsigned int key, int value);
    int ReadAuxiliaryTailIntByRow(int field, unsigned int row) const;
    void WriteAuxiliaryTailIntByRow(int field, unsigned int row, int value);
    int ReadExtendedTailIntByKey(int field, unsigned int key) const;
    float ReadExtendedTailFloatByKey(int field, unsigned int key) const;
    void WriteExtendedTailIntByKey(int field, unsigned int key, int value);
    int ReadExtendedTailIntByRow(int field, unsigned int row) const;
    void WriteExtendedTailIntByRow(int field, unsigned int row, int value);
    int ReadLookupIntByKey(int field, unsigned int key) const;
    void WriteLookupIntByKey(int field, unsigned int key, int value);
    char* ReadLookupTextByRow(int field, unsigned int row, char* output) const;
    int ReadManagerIntByRow(int field, unsigned int row) const;
    void CreatePrimaryTableStorage();
    void ReleasePrimaryTableStorage();
    void ClearSecondaryTableRows();
    void EraseTreeNode(int key);
    bool SelectTransferSection(unsigned int sections, unsigned int section,
                               unsigned int copySections, DatabaseBufferTransfer& transfer);
    void TransferSectionMarker(char*& cursor, DatabaseBufferTransfer& transfer);
    unsigned int CountPayloadRows() const;
    unsigned int GetPayloadRowKey(int row) const;
    unsigned int GetAuxiliaryGroupRowKey(int row, int group) const;
    int ReadPayloadReferenceByKey(int field, unsigned int key) const;
    int ReadPayloadValueByKey(int field, unsigned int key) const;
    void WritePayloadValueByKey(int field, unsigned int key, int value);
    int ReadPayloadReferenceByRow(int field, unsigned int row) const;
    int ReadPayloadValueByRow(int field, unsigned int row) const;
    void WritePayloadValueByRow(int field, unsigned int row, int value);
    int ReadPayloadIntByKey(int field, unsigned int key) const;
    void WritePayloadIntByKey(int field, unsigned int key, int value);
    int ReadSecondaryPayloadIntByKey(int field, unsigned int key) const;
    void WriteSecondaryPayloadIntByKey(int field, unsigned int key, int value);
    int ReadPayloadIntByRow(int field, unsigned int row) const;
    void WritePayloadIntByRow(int field, unsigned int row, int value);
    unsigned int ReadPayloadRowWord(int forwarded, unsigned int row, unsigned char field) const;
    void WritePayloadRowWord(int forwarded, unsigned int row, unsigned char field, unsigned int value);
    unsigned int GetPayloadHighFlag(int forwarded) const;
    void SetPayloadHighFlag(int forwarded, int enabled);
    unsigned int CountPayloadEntries(int forwarded) const;
    unsigned int GetPayloadEntryFirstWord(int forwarded, unsigned int entry) const;
    unsigned int GetPayloadEntrySecondWord(int forwarded, unsigned int entry) const;
    int GetPayloadEntryThirdWord(int forwarded, unsigned int entry) const;
    int GetPayloadEntryFourthWord(int forwarded, unsigned int entry) const;
    unsigned int GetPayloadEntryFifthWord(int forwarded, unsigned int entry) const;
    void ResetPayloadEntries(int forwarded);
    void AppendPayloadEntry(int forwarded, unsigned int first, unsigned int second, int third,
                            unsigned int fifth, int fourth);
    int ReadLookupTailIntByKey(int field, unsigned int key) const;
    void WriteLookupTailIntByKey(int field, unsigned int key, int value);
    char* ReadLookupTextByKey(int field, unsigned int key, char* output) const;
    void WriteAuxiliaryTextByKey(int field, unsigned int key, const char* text);
    unsigned short* ReadAuxiliaryWideTextByKey(int field, unsigned int key, unsigned short* output) const;

    void CopyRowLabel(unsigned int row, unsigned short* text, unsigned int capacity) const;
    void SetRowLabel(unsigned int row, const unsigned short* text);
    DatabaseStoredRow* GetRow(unsigned int row) const;
    cHighScores* GetStoredRowPayload(int row) const;
    void SetRowWord(unsigned int row, int field, unsigned int value);
    unsigned int GetRowColumn(unsigned int row, int field) const;
    unsigned int GetRowWord(unsigned int row, int field) const;
    void UpdateRowColumn(unsigned int row, int field, unsigned int value);
    void AccumulateRowCounters(unsigned int row, unsigned int amount);
    int SetRowStatusFlag(unsigned int row, int field);
    int TrySetRowPrimaryFlag(unsigned int row, int field, int omitThreshold);
    int TrySetRowSecondaryFlag(unsigned int row, int field, int omitThreshold);
    int TrySetRowExtendedFlag(unsigned int row, int field, int omitThreshold);
    int TrySetRowTailFlag(unsigned int row, int field, int omitThreshold);
    int TrySetRowAuxiliaryFlag(unsigned int row, int field, int omitThreshold);
    int GetRowPrimaryFlag(unsigned int row, int field) const;
    int GetRowFlag60Bit8(unsigned int row, int field) const;
    int GetRowSecondaryFlag(unsigned int row, int field) const;
    int GetRowExtendedFlag(unsigned int row, int field) const;
    int GetRowTailFlag(unsigned int row, int field) const;
    unsigned int GetRowPrimaryFlagThreshold(unsigned int row, int field) const;
    unsigned int GetRowSecondaryFlagThreshold(unsigned int row, int field) const;
    unsigned int GetRowExtendedFlagThreshold(unsigned int row, int field) const;
    unsigned int CountRowPrimaryFlags(unsigned int row) const;
    unsigned int CountRowSecondaryFlags(unsigned int row) const;
    unsigned int CountRowExtendedFlags(unsigned int row) const;
    unsigned int CountRowTailFlags(unsigned int row) const;
    unsigned int GetRowSectionCount(unsigned int row, int section) const;
    unsigned int GetRowSectionEntryHalfword(unsigned int row, int section, int index) const;
    unsigned int GetRowSectionEntryWord(unsigned int row, int section, int index) const;
    void IncrementRowCounterPairs(unsigned int row, int incrementFirstPartner, int incrementSecondPair, int incrementThirdPair);
    unsigned int GetRowTailFlagThreshold(unsigned int row, int field) const;
    void AppendRowSectionEntry(unsigned int row, int section, int first, int second, int third);
    int GetRowSectionType(unsigned int row, int section) const;
    int GetRowSectionCapacity(unsigned int row, int section) const;
    void ReadRowSectionEntryText(unsigned int row, int section, int index, unsigned short* output, int forwardedValue) const;
    unsigned int GetRowSectionEntryField(unsigned int row, int section, int index, int field) const;
    void SetRowBit(unsigned int row, unsigned int bit);
    int TestRowBit(unsigned int row, unsigned int bit) const;
    int GetSelectedStoredRow() const;
    unsigned int IsStoredRowDirty(unsigned int row) const;
    void ClearStoredRowDirty(unsigned int row);
    void MarkStoredRowDirty(unsigned int row);
    unsigned int GetStoredRowCount() const;

    int StoreRowLabelAndWord(const unsigned short* text, unsigned int word);
    void CopyLabelRowText(unsigned int row, unsigned short* text, unsigned int capacity) const;
    unsigned int GetLabelRowWord(unsigned int row) const;
    void SetLabelRowWord(unsigned int row, unsigned int word);
    int AppendLabelRow(const unsigned short* text);
    unsigned int CountLabelRows() const;
    void ClearLabelRows();
    int HasLabelRowWord(unsigned int word) const;
    void ClearSchedule(int level);
    unsigned int AddGame(int level, unsigned int homeTeam, unsigned int awayTeam,
                                 int day, int time, int mark);
    void MarkGamePlayed(int level, unsigned int game);
    int IsScheduleOver(int level) const;
    int GetCurrentDay() const;
    int GetCurrentTime() const;
    void GetCurrentDayAndTime(int* day, int* time) const;
    int GetGameInningRuns(unsigned int game, int side, unsigned char inning, int level) const;
    int GetGameRuns(unsigned int game, int side, int level) const;
    int GetGameHits(unsigned int game, int side, int level) const;
    int GetGameErrors(unsigned int game, int side, int level) const;
    void SetGameMode(int mode);
    int GetGameMode() const;
    unsigned int GetNextGame(int level) const;
    unsigned int CountGames(int level) const;
    int GetLastGame(int level) const;
    unsigned int GetGameTeam(unsigned int game, int side, int level) const;
    unsigned short GetGameDay(unsigned int game, int level) const;
    unsigned int GetGameTime(unsigned int game, int level) const;
    unsigned int GetGameMark(unsigned int game, int level) const;
    unsigned int GetGameInnings(unsigned int game, int level) const;
    int IsGamePlayed(unsigned int game, int level) const;
    unsigned int CountLinkRows() const;
    void ClearLinkRows();
    void ClearLinkAndCompactRows();
    void CopyLinkRowHeader(unsigned int row, unsigned int* firstWord,
                           unsigned int* secondWord, unsigned short* tag) const;
    unsigned int CountLinkRowSectionValues(unsigned int row, unsigned int section) const;
    unsigned int GetLinkRowSectionValue(unsigned int row, unsigned int section, unsigned char index) const;
    unsigned int GetLinkRowTag(unsigned int row) const;
    unsigned int AppendLinkRow(const DatabaseLinkRow* row);
    unsigned int CountFirstLinkListRows() const;
    unsigned int GetFirstLinkListRowFirstWord(unsigned int row) const;
    unsigned int GetFirstLinkListRowSecondWord(unsigned int row) const;
    unsigned int GetFirstLinkListRowTag(unsigned int row) const;
    unsigned int AppendFirstLinkListRow(unsigned int firstWord, unsigned int secondWord, unsigned short tag);
    unsigned int CountSecondLinkListRows() const;
    unsigned int GetSecondLinkListRowFirstWord(unsigned int row) const;
    unsigned int GetSecondLinkListRowSecondWord(unsigned int row) const;
    unsigned int GetSecondLinkListRowTag(unsigned int row) const;
    unsigned int AppendSecondLinkListRow(unsigned int firstWord, unsigned int secondWord, unsigned short tag);
    int AppendCompactRow(const DatabaseCompactRow* row);
    void RemoveCompactRow(unsigned int row);
    unsigned int CountCompactRows() const;
    DatabaseCompactRow* GetCompactRow(unsigned int row) const;
    void ClearCompactRows();

    unsigned char GetFielderIndex(unsigned int teamID, unsigned int lineup, unsigned int position) const;
    void SetFielder(unsigned int teamID, unsigned int lineup, unsigned int position, unsigned int playerID);
    unsigned int GetRotationPlace(unsigned int teamID) const;
    unsigned char CountTeamPlayers(unsigned int teamID) const;
    int CountLongRelievers(unsigned int teamID) const;
    int CountMiddleRelievers(unsigned int teamID) const;
    int CountSetupMen(unsigned int teamID) const;
    int CountClosers(unsigned int teamID) const;
    void SetBatterPosition(unsigned int teamID, unsigned int lineup, unsigned int spot, unsigned int position);
    unsigned int GetBatterPosition(unsigned int teamID, unsigned int lineup, unsigned int spot) const;
    unsigned int GetTradeBlockPlayer(unsigned int teamID, unsigned int place) const;
    unsigned int GetDisabledPlayer(unsigned int teamID, unsigned int list, unsigned int place) const;
    int CountPositions(unsigned int teamID, unsigned int lineup) const;
    int CountBatters(unsigned int teamID, unsigned int lineup) const;
    int IsFielder(unsigned int teamID, unsigned int playerID, unsigned int lineup) const;
    int FindBatter(unsigned int teamID, unsigned int playerID, unsigned int lineup, int* spot) const;
    int IsBatter(unsigned int teamID, unsigned int playerID, unsigned int lineup) const;
    void ResetRotations();
    int CountStarters(unsigned int teamID) const;
    unsigned int GetStarter(unsigned int teamID, unsigned int place) const;
    unsigned char GetStarterIndex(unsigned int teamID, unsigned int place) const;
    unsigned int GetNextStarter(unsigned int teamID) const;
    unsigned char GetNextStarterIndex(unsigned int teamID) const;
    void AddStarter(unsigned int teamID, unsigned int playerID);
    void SetStarter(unsigned int teamID, unsigned int playerID, unsigned int place);
    void AdvanceRotation(unsigned int teamID);
    void SetNextStarter(unsigned int teamID, unsigned int playerID);
    int FindStarter(unsigned int teamID, unsigned int playerID, int* place) const;
    bool IsStarter(unsigned int teamID, unsigned int playerID) const;
    void AddLongReliever(unsigned int teamID, unsigned int playerID);
    void AddMiddleReliever(unsigned int teamID, unsigned int playerID);
    void AddSetupMan(unsigned int teamID, unsigned int playerID);
    void AddCloser(unsigned int teamID, unsigned int playerID);
    void RemoveLongReliever(unsigned int teamID, unsigned int playerID);
    void RemoveMiddleReliever(unsigned int teamID, unsigned int playerID);
    void RemoveSetupMan(unsigned int teamID, unsigned int playerID);
    void RemoveCloser(unsigned int teamID, unsigned int playerID);
    void SetLongReliever(unsigned int teamID, unsigned int place, unsigned int playerID);
    void SetMiddleReliever(unsigned int teamID, unsigned int place, unsigned int playerID);
    void SetSetupMan(unsigned int teamID, unsigned int place, unsigned int playerID);
    void SetCloser(unsigned int teamID, unsigned int place, unsigned int playerID);
    unsigned int GetLongReliever(unsigned int teamID, unsigned int place) const;
    unsigned int GetMiddleReliever(unsigned int teamID, unsigned int place) const;
    unsigned int GetSetupMan(unsigned int teamID, unsigned int place) const;
    unsigned int GetCloser(unsigned int teamID, unsigned int place) const;
    unsigned int GetFielder(unsigned int teamID, unsigned int lineup, int position) const;
    int FindFielder(unsigned int teamID, unsigned int playerID, unsigned int lineup, PlayerPosition* position) const;
    unsigned int GetBatter(unsigned int teamID, unsigned int lineup, unsigned int spot) const;
    unsigned char GetBatterIndex(unsigned int teamID, unsigned int lineup, unsigned int spot) const;
    void ChooseNextStarter(unsigned int teamID, int unk);
    int GetRosterProblem(unsigned int teamID) const;
    int GetDisabledDaysLeft(unsigned int teamID, unsigned int list, unsigned int playerID, int day) const;
    int FindLongReliever(unsigned int teamID, unsigned int playerID, int* place) const;
    int IsLongReliever(unsigned int teamID, unsigned int playerID) const;
    int FindMiddleReliever(unsigned int teamID, unsigned int playerID, int* place) const;
    int IsMiddleReliever(unsigned int teamID, unsigned int playerID) const;
    int FindSetupMan(unsigned int teamID, unsigned int playerID, int* place) const;
    int IsSetupMan(unsigned int teamID, unsigned int playerID) const;
    int FindCloser(unsigned int teamID, unsigned int playerID, int* place) const;
    int IsCloser(unsigned int teamID, unsigned int playerID) const;
    bool IsOnTeam(unsigned int playerID, unsigned int teamID) const;
    void RemoveTeamPlayer(unsigned int teamID, unsigned int playerID);
    void ClearRoster(unsigned int teamID, int keepDisabled);
    int AddToTradeBlock(unsigned int teamID, unsigned int playerID);
    void RemoveFromTradeBlock(unsigned int teamID, unsigned int playerID);
    unsigned int CountTradeBlock(unsigned int teamID) const;
    void ClearTradeBlock(unsigned int teamID);
    int IsOnTradeBlock(unsigned int teamID, unsigned int playerID) const;
    int AddDisabledPlayer(unsigned int teamID, unsigned int list, unsigned int playerID, unsigned int day);
    void RemoveDisabledPlayer(unsigned int teamID, unsigned int list, unsigned int playerID);
    unsigned int CountDisabledPlayers(unsigned int teamID, unsigned int list) const;
    void SetStoredScalar(int field, unsigned int word);
    unsigned int GetStoredScalar(int field) const;

    void WriteAuxiliaryGroupIntByKey(int field, unsigned int key, int group, int value);
    void WriteAuxiliaryGroupSubindexIntByKey(int field, unsigned int key, int group, int subindex, int value);
    float ReadAuxiliaryGroupFloatByKey(int field, unsigned int key, int group) const;
    float ReadAuxiliarySlotFloatByKey(int field, unsigned int key, int slot) const;
    int ReadAuxiliarySlotIntByKey(int field, unsigned int key, int slot) const;
    void WriteAuxiliarySlotIntByKey(int field, unsigned int key, int slot, int value);
    void WriteExtendedGroupIntByKey(int field, unsigned int key, int group, int value);
    void WriteExtendedGroupSubindexIntByKey(int field, unsigned int key, int group, int subindex, int value);
    int ReadLookupPairIntByKey(int field, unsigned int key, int second) const;
    void WriteLookupPairIntByKey(int field, unsigned int key, int second, int value);
    float ReadLookupPairFloatByKey(int field, unsigned int key, int second) const;

    void WriteAuxiliaryGroupIntByRow(int field, unsigned int row, int group, int value);
    void WriteAuxiliaryGroupSubindexIntByRow(int field, unsigned int row, int group, int subindex, int value);
    void WriteAuxiliarySlotIntByRow(int field, unsigned int row, int slot, int value);
    void WriteExtendedGroupIntByRow(int field, unsigned int row, int group, int value);

    // The extended descriptor owns its primary, group and tail indexes.
    struct ExtendedDescriptor : public DatabaseTableDescriptor {
        ExtendedDescriptor();
        virtual ~ExtendedDescriptor();
        virtual void ClearRows();
        virtual void ClearRow(unsigned int key);
        virtual int EraseRow(unsigned int key);
        virtual void CreateStorage();
        virtual void ReleaseStorage();
        virtual void LoadFromText();
        virtual void PrepareSecondaryRows();
        virtual void ClearSecondaryRows();
        virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer);

        cDatabaseIndex* mIndex;
        DatabaseIndexGroup mGroups[2];
        cDatabaseIndex* mTailIndex;
    };

    DatabaseEmailInbox* GetEmailInbox() { return mEmailInbox; }
    cOwnerFinances* GetOwnerFinances() { return mOwnerFinances; }
    cOwnerStadium* GetOwnerStadium() { return mOwnerStadium; }
    DatabasePairedRowArray* GetPairedRows(int array) { return mPairedRows[array]; }
    cTeamRivals* GetTeamRivals() { return mTeamRivals; }

    unsigned int CountTable0Rows() const;
    unsigned int CountManagerRows() const;
    unsigned int CountTable1Rows() const;
    unsigned int CountTable2Rows() const;
    unsigned int CountTable3Rows() const;
    unsigned int CountTable4Rows() const;
    unsigned int GetTable0RowKey(int row) const;
    unsigned int GetManagerRowKey(int row) const;
    unsigned int GetTable1RowKey(int row) const;
    unsigned int GetTable2RowKey(int row) const;
    unsigned int GetTable3RowKey(int row) const;
    unsigned int GetTable4RowKey(int row) const;

private:
    cGameSettings* mSettings;             // 0x00
    DatabaseLabelRows* mLabelRows;        // 0x04
    DatabaseStoredRows* mRows;
    DatabasePairedRowArray* mPairedRows[4]; // 0x0C
    DatabaseLinkStore* mLinkRows;         // 0x1C
    DatabaseCompactRows* mCompactRows; // 0x20
    DatabaseQuantizedValueBank* mValueBank; // 0x24
    DatabaseScalarStore* mScalarStore; // 0x28
    DatabaseEmailInbox* mEmailInbox; // 0x2C
    cOwnerFinances* mOwnerFinances; // 0x30
    cOwnerStadium* mOwnerStadium; // 0x34
    DatabasePayloadDescriptor mPayloadTable; // 0x38
    DatabaseLookupDescriptor mKeyLookupTable; // 0x4C
    cTeamRivals* mTeamRivals; // 0x68
    DatabaseTable0PrimaryDescriptor mTable0; // 0x6C
    DatabaseTable0PrimaryDescriptor mManagerTable; // 0x8C
    DatabaseTable0SecondaryDescriptor mTable0Storage; // 0xAC
    DatabaseTable1PrimaryDescriptor mTable1; // 0xBC
    DatabaseTable1SecondaryDescriptor mTable1Storage; // 0xDC
    DatabaseTable2PrimaryDescriptor mTable2; // 0xEC
    DatabaseTable2SecondaryDescriptor mTable2Storage; // 0x10C
    DatabaseTable3PrimaryDescriptor mTable3; // 0x11C
    DatabaseTable3SecondaryDescriptor mTable3Storage; // 0x13C
    DatabaseTable4PrimaryDescriptor mTable4; // 0x14C
    DatabaseTable4SecondaryDescriptor mTable4Storage; // 0x16C
    DatabaseAuxiliaryDescriptor mAuxiliaryTable; // 0x17C
    ExtendedDescriptor mExtendedTable; // 0x1C0
    DatabaseNodeTreeOwner* mNodeTreeOwner; // 0x1E8
    int mPrimaryStorageActive; // 0x1EC

public:
    int mIsCopyingPlayers; // 0x1F0 1 while a club's players are copied for a game
    float mSalaryBase; // 0x1F4 a salary is this plus the stored byte times the step
    float mSalaryStep; // 0x1F8
    float mStaffSalaryBase; // 0x1FC the same for the staff
    float mStaffSalaryStep; // 0x200
    float mMoneyStep; // 0x204 a club's money is stored in steps of this
    unsigned int mFirstPlayerID; // 0x208 the player in the first row
};

extern cDatabaseTableManager* lbl_8061930C;

extern "C" {
unsigned int FindDatabaseKeyByValue(cHashTable* const& hash, int value, int payload);
unsigned int FindAuxiliaryDatabaseKeyByValue(cHashTable* const& hash, int value, int payload);
}

// The sets of statistics a player can be asked about: last year and this year in the majors, and this
// year at each level of the minors.
enum DatabaseStatSet {
    STATS_LAST_YEAR,
    STATS_THIS_YEAR,
    STATS_AAA,
    STATS_AA,
    STATS_A
};

// The parts of the database that TransferSections can save, a bit for each.
enum DatabaseSection {
    SECTION_GAME_OPTIONS = 0x1,
    SECTION_SETTINGS = 0x10,
    SECTION_ROSTERS = 0x100,
    SECTION_PLAYER_YEARS = 0x200,
    SECTION_SEASON = 0x1000,
    SECTION_SCHEDULES = 0x2000,
    SECTION_OWNER_STADIUM = 0x10000,
    SECTION_OWNER_FINANCES = 0x20000,
    SECTION_LABELS = 0x100000,
    SECTION_PROFILE_HEADERS = 0x200000,
    SECTION_PROFILES = 0x400000,
    SECTION_LARGER_SEASON = 0x10000000,  // room for the larger kind of season
    SECTION_SMALLER_SEASON = 0x20000000  // room for the smaller kind
};

// What the saved file of each kind of season has, and what the menus keep while a game is played.
enum {
    DYNASTY_SECTIONS = 0x1101311,
    OWNER_SECTIONS = 0x2131311,
    MENU_SECTIONS = 0x3531311
};

// The names that the keys of the clubs outside the leagues are made from.
extern const char* gAmericanLeagueName;
extern const char* gNationalLeagueName;
extern const char* gLegendsName;
extern const char* gHeroesName;
extern const char* gFirstEATeamName;
extern const char* gSecondEATeamName;

// The two all-star clubs, the four clubs that the game adds (legends, heroes and EA's own two), and
// any of the six.
bool IsAllStarTeam(unsigned int teamID);
int IsBonusTeam(unsigned int teamID);
int IsSpecialTeam(unsigned int teamID);

// The healthy players that a team has to have. A club with fewer hitters cannot play, and one that
// would have fewer of either cannot lose a player.
enum { MIN_HEALTHY_PITCHERS = 7, MIN_HEALTHY_HITTERS = 10 };

// The ballparks: 30 of the major league clubs, 16 that are nobody's home, three each for the AAA, AA
// and A clubs, and the one that an owner builds. Two of the A ballparks are those of the spring games
// (PARK_SPRING_1 and PARK_SPRING_2). A few that are different from the others have the names of
// their stadium models.
enum {
    BALLPARK_DET = 5,
    BALLPARK_BOS = 8,
    BALLPARK_MIN = 10,
    BALLPARK_RFK = 20,
    BALLPARK_TOR = 24,
    BALLPARK_TB = 25,
    BALLPARK_NYY = 29,
    FIRST_NEUTRAL_BALLPARK = 30,
    BALLPARK_ASTR = FIRST_NEUTRAL_BALLPARK,
    BALLPARK_HIRA = 37,
    BALLPARK_OLYM = 39,
    BALLPARK_VETE = 45,
    FIRST_MINOR_LEAGUE_BALLPARK = 46,
    FIRST_AA_BALLPARK = 49,
    FIRST_A_BALLPARK = 52,
    NUM_BALLPARKS = 56
};

// The ballparks. A team, by its number, has one or two of them, and a ballpark has a stadium model
// for each time of day it can be played in.
int GetAllStarBallpark(int year);
int HostsAllStarGame(int team, int day);
int HasBallpark(int team);
int HasSecondBallpark(int team);
int GetTeamBallpark(int team);
int GetTeamSecondBallpark(int team);
int HasStadium(int ballpark, int timeOfDay);
int GetStadiumBallpark(int stadium);
bool IsNeutralBallpark(int ballpark);
int IsMinorLeagueBallpark(int ballpark);
int GetStadiumTeam(int stadium, int isNeutral, int isMinors);
int GetStadium(int ballpark, int timeOfDay);
int GetBallparkTeam(int ballpark, int isNeutral, int isMinors);
int IsNeutralStadium(int stadium);
int UsesCoopOverlays(int stadium);

// The side a batter hits from against a pitcher: 1 for the right.
int BatsRight(int throws, int bats);
// The numbers that what is picked once for a person or an organization is picked by.
unsigned int GetPlayerTextSeed(unsigned int playerID);
unsigned int GetDemandSeed(unsigned int person);
unsigned int GetGoalSeed(unsigned int organization);
// The key of a player that the game made up.
unsigned int GetCreatedPlayerKey(int number);
// Whether a player with one or two rated positions can play a position.
int CanPlayPosition(int position, int firstPosition, int secondPosition);
int CanPlayPosition(int position, int ratedPosition);

// What a player's overall rating is made from. The ratings are from 0 to 1.
struct PlayerOverall {
    int mPosition;              // 0x00
    int mStarPower;             // 0x04 0 to 5
    float mStamina;             // 0x08
    float mFastballVelocity;    // 0x0C
    float mFastballControl;     // 0x10
    int mPitchTypes[4];         // 0x14 the pitches after the fastball; 0 for none
    float mPitchControl[4];     // 0x24
    float mPitchMovement[4];    // 0x34
    float mPower[2];            // 0x44 against each hand
    float mContact[2];          // 0x4C the same
    float mArmStrength;         // 0x54
    float mArmAccuracy;         // 0x58
    float mSpeed;               // 0x5C
    float mFielding;            // 0x60
};

// Weighs the ratings that count at a position.
float CalculateOverall(const PlayerOverall* player);
// A player's overall rating, from 0 to 1: as he is in a game, or in the database without one.
float GetPlayerOverall(unsigned int playerID, cBackend* backend);

// Copies bytes from a cursor in the memory-card data and moves the cursor past them.
extern "C" void ReadDatabaseCursorBytes(cDatabaseTableManager* manager, char*& cursor, void* bytes,
                                        unsigned int width);

#endif
