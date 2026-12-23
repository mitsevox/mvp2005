// databaseload.cpp: makes the game's database, fills it from the disc and moves it to and from saved
// games. The path and the names are ours (evidence.tsv).
#include "common/database/databasetablemanager.h"

#include "common/clamp.h"
#include "common/database/databasecolumns.h"
#include "common/database/databaseemailkinds.h"
#include "common/database/databaseindex.h"
#include "common/database/databasepairedrows.h"
#include "common/database/databaserows.h"
#include "common/database/databasetuningstorage.h"
#include "common/database/gamesettings.h"
#include "common/database/ingamedata/backend.h"
#include "common/database/ingamedata/pitchlog.h"
#include "common/database/ownerfinances.h"
#include "common/database/ownerstadium.h"
#include "common/database/season.h"
#include "common/database/seasoncalendar.h"
#include "common/deleteandclear.h"
#include "gc/exception/gameloop.h"
#include "realcore/realsystem/synctask.h"
#include "common/frontend/fesettings.h"
#include "common/assetmanager/assetmanager.h"

#include <stdlib.h>
#include <string.h>

// Reading text (gamelib): how many characters come before the next stop, and a number in hexadecimal.
int GetTokenLength(const char* text, char stop);
unsigned int ReadHexNumber(const char* text, int length);

// The archives of the rosters and of the players that the game makes up (assetmanager_all.cpp).
void LoadDatabaseBuffer();
void ReleaseDatabaseBuffer();
void LoadRookieBuffer();
void ReleaseRookieBuffer();

// Copies the size that is kept behind the sections.
inline void CopySize(void* to, const void* from, unsigned int size)
{
    memcpy(to, from, size);
}

// The most games in the schedule of a season, for each level.
enum {
    MAX_GAMES_MAJOR = 2442,
    MAX_GAMES_AAA = 2172,
    MAX_GAMES_AA = 2140,
    MAX_GAMES_A = 2112
};

// The most columns a table can have in its text file, and what a column can hold.
enum { MAX_TEXT_COLUMNS = 128, MAX_TEXT_PATH = 272, ROWS_PER_TURN_LOADING = 500 };
enum {
    COLUMN_INT = 0,
    COLUMN_TEXT = 3
};

// The type of a column by its name, or -1 for a name that no table has.
inline int GetColumnType(const char* name, int length)
{
    int type, column;
    return lbl_80619300->FindValues(type, column, name, length) ? type : -1;
}

// The number of a column in its table by its name, or -1.
inline int GetColumn(const char* name, int length)
{
    int type, column;
    return lbl_80619300->FindValues(type, column, name, length) ? column : -1;
}

// Makes the scorekeepers of the two games that can be on, and what both know about the park.
void cGameSettingsStore::Create()
{
    if (!lbl_806192E0)
        lbl_806192E0 = new ((cMemHeap*)0) cGameSettingsStore;
}

// Deletes the scorekeepers.
void cGameSettingsStore::Destroy()
{
    DELETE_AND_CLEAR(lbl_806192E0);
}

// The pitches are logged for the first game.
cGameSettingsStore::cGameSettingsStore()
{
    mConditions = new ((cMemHeap*)0) cGameConditions;
    for (int i = 0; i < 2; ++i)
        mGames[i] = new ((cMemHeap*)0) cBackend(mConditions);
    mConditions->mPitchLog->mBackend = mGames[0];
}

// Deletes the scorekeepers and then the conditions they share.
cGameSettingsStore::~cGameSettingsStore()
{
    for (int i = 0; i < 2; ++i)
        DELETE_AND_CLEAR(mGames[i]);
    DELETE_AND_CLEAR(mConditions);
}

// The key of a row of the table, or 0 when there is no such row.
unsigned int cDatabaseIndex::GetRowKey(int row) const
{
    unsigned int key = 0;
    int first = -1;
    int second = -1;
    int i = 0;
    int count = mLookup->GetCount();
    for (i = 0; i < count; ++i) {
        mLookup->GetValues(first, second, i);
        if (first == row) {
            key = mLookup->GetKeyAt(i);
            break;
        }
    }
    return key;
}

// Fills the table from its text file. The first line names the columns, each after a space and before
// a comma, and ends with a semicolon. A row is its key, in hexadecimal, and a value for each column,
// written the same way. The row of a key that the table has already is written over.
void cDatabaseIndex::LoadFromText()
{
    if (strlen(mSourceName) == 0 || CalculateChecksum() == mChecksum)
        return;

    ClearRows();
    char path[MAX_TEXT_PATH];
    strcpy(path, mSourceName);
    int length = 0;
    char* text = (char*)LoadResource(path, 0x100, 4, &length);
    ReportDebugMessage("Data ptr value is 0x%08X", text);
    char* end = text + length;
    ReportDebugMessage(" End of file is 0x%08X\n", end);
    if (text && length > 0) {
        int columns[MAX_TEXT_COLUMNS];
        int types[MAX_TEXT_COLUMNS];
        char* position = text;
        int columnCount = 0;
        while (*position != ';') {
            while (*position != ' ')
                ++position;
            ++position;
            int size = GetTokenLength(position, ',');
            if (size > 0) {
                types[columnCount] = GetColumnType(position, size);
                columns[columnCount] = GetColumn(position, size);
                position += size + 1;
                ++columnCount;
            } else {
                ++position;
            }
        }
        char next = *position;
        while (position < end && !(next >= '0' && next <= '9') && next != '-')
            next = *++position;

        // The second number that is kept with a key, which nothing uses here.
        int unused = 0;
        int row = -1;
        while (position < end) {
            row = -1;
            unsigned int key = ReadHexNumber(position, 0);
            if (key != 0) {
                while (*position != ',')
                    ++position;
                ++position;
                if (!mLookup->FindValues(row, unused, key)) {
                    row = mLookup->GetCount();
                    mLookup->SetEntry(row, row, key);
                }
                if (row % ROWS_PER_TURN_LOADING == 0)
                    SYNCTASK_run(0);
                int column = 0;
                while (*position != ';') {
                    while (*position != ' ' && *position != ',')
                        ++position;
                    ++position;
                    if (column < columnCount) {
                        switch (types[column]) {
                        case COLUMN_INT: {
                            int value = atoi(position);
                            WriteInt(columns[column], row, value);
                            break;
                        }
                        case COLUMN_TEXT: {
                            int size = GetTokenLength(position, ',');
                            if (size > 0)
                                WriteText(columns[column], row, position, size);
                            else
                                WriteText(columns[column], row, "", 0);
                            break;
                        }
                        }
                    }
                    ++column;
                    while (*position != ',')
                        ++position;
                    ++position;
                }
            }
            next = *position;
            while (position < end && !(next >= '0' && next <= '9') && next != '-')
                next = *++position;
        }
    }
    mChecksum = CalculateChecksum();
    ReleaseResourceArchiveBuffer(text, 4);
}

// The number that a text about a player is picked by. It is his key, so he always gets the same one.
unsigned int GetPlayerTextSeed(unsigned int playerID)
{
    return playerID;
}

// The same for what a player, a coach, a scout or a trainer asks for in a contract.
unsigned int GetDemandSeed(unsigned int person)
{
    return person;
}

// The same for the goals that an owner sets.
unsigned int GetGoalSeed(unsigned int organization)
{
    return organization;
}

// Makes the database.
void cDatabaseTableManager::Create()
{
    if (!lbl_8061930C)
        lbl_8061930C = new ((cMemHeap*)0) cDatabaseTableManager;
}

// Deletes the database.
void cDatabaseTableManager::Destroy()
{
    DELETE_AND_CLEAR(lbl_8061930C);
}

// Makes the tables and everything else that is kept with them. There can be only one database.
cDatabaseTableManager::cDatabaseTableManager()
    : mSettings(0),
      mLabelRows(0),
      mRows(0),
      mLinkRows(0),
      mCompactRows(0),
      mValueBank(0),
      mScalarStore(0),
      mEmailInbox(0),
      mOwnerFinances(0),
      mOwnerStadium(0),
      mTeamRivals(0),
      mTable0("", 116),
      mManagerTable("manager.dat", 36),
      mTable0Storage(80),
      mTable1("", 80),
      mTable1Storage(80),
      mTable2("", 80),
      mTable2Storage(80),
      mTable3("", 120),
      mTable3Storage(120),
      mTable4("", 50),
      mTable4Storage(50),
      mNodeTreeOwner(0),
      mPrimaryStorageActive(0),
      mIsCopyingPlayers(0),
      mSalaryBase(100000.0f),
      mSalaryStep(100000.0f),
      mStaffSalaryBase(50000.0f),
      mStaffSalaryStep(50000.0f),
      mMoneyStep(100000.0f)
{
    if (lbl_8061930C) {
        delete this;
        return;
    }

    for (DatabaseTeamLevel level = kTeamLevelMajor; level < kTeamLevelCount; ++level)
        mPairedRows[level] = 0;
    mPayloadTable.CreateStorage();
    mKeyLookupTable.CreateStorage();
    mManagerTable.CreateStorage();
    mTable0Storage.CreateStorage();
    mTable1Storage.CreateStorage();
    mTable2Storage.CreateStorage();
    mTable3Storage.CreateStorage();
    mTable4Storage.CreateStorage();
    mAuxiliaryTable.CreateStorage();
    mExtendedTable.CreateStorage();
    if (!mSettings)
        mSettings = new ((cMemHeap*)0) cGameSettings;
    if (!mLabelRows)
        mLabelRows = new ((cMemHeap*)0) DatabaseLabelRows;
    if (!mRows)
        mRows = new ((cMemHeap*)0) DatabaseStoredRows;
    if (!mPairedRows[kTeamLevelMajor])
        mPairedRows[kTeamLevelMajor] = new ((cMemHeap*)0) DatabasePairedRowArray(MAX_GAMES_MAJOR);
    if (!mPairedRows[kTeamLevelAAA])
        mPairedRows[kTeamLevelAAA] = new ((cMemHeap*)0) DatabasePairedRowArray(MAX_GAMES_AAA);
    if (!mPairedRows[kTeamLevelAA])
        mPairedRows[kTeamLevelAA] = new ((cMemHeap*)0) DatabasePairedRowArray(MAX_GAMES_AA);
    if (!mPairedRows[kTeamLevelA])
        mPairedRows[kTeamLevelA] = new ((cMemHeap*)0) DatabasePairedRowArray(MAX_GAMES_A);
    if (!mLinkRows)
        mLinkRows = new ((cMemHeap*)0) DatabaseLinkStore;
    if (!mCompactRows)
        mCompactRows = new ((cMemHeap*)0) DatabaseCompactRows;
    if (!mValueBank)
        mValueBank = new ((cMemHeap*)0) DatabaseQuantizedValueBank;
    if (!mScalarStore)
        mScalarStore = new ((cMemHeap*)0) DatabaseScalarStore;
    if (!mEmailInbox)
        mEmailInbox = new ((cMemHeap*)0) DatabaseEmailInbox;
    if (!mOwnerFinances)
        mOwnerFinances = new ((cMemHeap*)0) cOwnerFinances;
    if (!mOwnerStadium)
        mOwnerStadium = new ((cMemHeap*)0) cOwnerStadium(mOwnerFinances->GetLedger());
    if (!mTeamRivals)
        mTeamRivals = new ((cMemHeap*)0) cTeamRivals(this);
    if (!mNodeTreeOwner)
        mNodeTreeOwner = new ((cMemHeap*)0) DatabaseNodeTreeOwner;
    lbl_8061930C = this;
}

// Deletes everything that is kept with the tables, and then the tables.
cDatabaseTableManager::~cDatabaseTableManager()
{
    DELETE_AND_CLEAR(mSettings);
    DELETE_AND_CLEAR(mLabelRows);
    DELETE_AND_CLEAR(mRows);
    DELETE_AND_CLEAR(mPairedRows[kTeamLevelMajor]);
    DELETE_AND_CLEAR(mPairedRows[kTeamLevelAAA]);
    DELETE_AND_CLEAR(mPairedRows[kTeamLevelAA]);
    DELETE_AND_CLEAR(mPairedRows[kTeamLevelA]);
    DELETE_AND_CLEAR(mLinkRows);
    DELETE_AND_CLEAR(mCompactRows);
    DELETE_AND_CLEAR(mValueBank);
    DELETE_AND_CLEAR(mScalarStore);
    DELETE_AND_CLEAR(mEmailInbox);
    DELETE_AND_CLEAR(mOwnerStadium);
    DELETE_AND_CLEAR(mOwnerFinances);
    DELETE_AND_CLEAR(mTeamRivals);
    DELETE_AND_CLEAR(mNodeTreeOwner);
}

// How many players the user can create.
enum { NUM_CREATED_PLAYERS = 25 };

// Fills the database with the rosters on the disc. The players that the user can create get their
// rows here, hidden until they are made.
void cDatabaseTableManager::LoadRosters()
{
    LoadDatabaseBuffer();
    mAuxiliaryTable.LoadFromText();
    mExtendedTable.LoadFromText();
    mKeyLookupTable.LoadFromText();
    mManagerTable.LoadFromText();
    mPayloadTable.LoadFromText();
    ReleaseDatabaseBuffer();
    ReloadTreeArchive();
    ClearSecondaryTableRows();
    ImportPrimaryTableStorage();

    for (unsigned int i = 0; i < NUM_CREATED_PLAYERS; ++i) {
        unsigned int playerID = GetCreatedPlayerKey(i);
        mAuxiliaryTable.InsertKey(playerID);
        mExtendedTable.InsertKey(playerID);
        WriteAuxiliaryIntByKey(PLAYERATTRIB_HIDDEN, playerID, 1);
    }

    char firstName[128];
    char lastName[128];
    ReadAuxiliaryTextByRow(PLAYERTEXT_FIRSTNAME, 0, firstName);
    ReadAuxiliaryTextByRow(PLAYERTEXT_LASTNAME, 0, lastName);
    mFirstPlayerID = HashScopedTableKey(firstName, lastName);
    AssignAudioIDs();
    if (cFESettings::Get()->mData.mUnk528 == 1)
        UpdateUnlockedPlayers(GetSelectedStoredRow());
}

// Gives each player without one the number of the recording of his last name.
void cDatabaseTableManager::AssignAudioIDs()
{
    cSeason* season = cSeason::Get();
    if (season == 0)
        return;
    for (unsigned int row = 0, count = CountAuxiliaryTableRows(); row < count; ++row) {
        if (ReadAuxiliaryIntByRow(PLAYERATTRIB_AUDIOID, row) == 0) {
            char lastName[128];
            ReadAuxiliaryTextByRow(PLAYERTEXT_LASTNAME, row, lastName);
            WriteAuxiliaryIntByRow(PLAYERATTRIB_AUDIOID, row, season->GetAudioID(lastName));
        }
    }
}

// Makes the tables of managers, coaches, scouts and trainers that only the menus have, and fills
// them.
void cDatabaseTableManager::OpenStaffTables()
{
    CreatePrimaryTableStorage();
    LoadRookieBuffer();
    ImportPrimaryTableStorage();
}

// Keeps what a season needs of those tables and deletes them, to make room for a game.
void cDatabaseTableManager::CloseStaffTables()
{
    PopulateSecondaryTableStorage();
    ReleaseRookieBuffer();
    ReleasePrimaryTableStorage();
}

// Writes the chosen sections to a buffer, or reads them back, as the transfer decides. The size of
// it all follows as the last word; the answer is that size.
unsigned int cDatabaseTableManager::TransferSections(char* buffer, unsigned int size, unsigned int sections,
                                                     int copySections, DatabaseBufferTransfer& transfer)
{
    char* cursor = buffer;
    if (SelectTransferSection(sections, SECTION_GAME_OPTIONS, copySections, transfer)) {
        mSettings->Transfer(cursor, transfer);
        TransferSectionMarker(cursor, transfer);
    }
    if (SelectTransferSection(sections, SECTION_SETTINGS, copySections, transfer)) {
        mSettings->TransferPlayerSettings(cursor, transfer);
        TransferSectionMarker(cursor, transfer);
    }
    if (SelectTransferSection(sections, SECTION_ROSTERS, copySections, transfer)) {
        PopulateSecondaryTableStorage();
        mPayloadTable.Transfer(cursor, transfer);
        mKeyLookupTable.Transfer(cursor, transfer);
        mManagerTable.Transfer(cursor, transfer);
        mTable0Storage.Transfer(cursor, transfer);
        mTable1Storage.Transfer(cursor, transfer);
        mTable2Storage.Transfer(cursor, transfer);
        mTable3Storage.Transfer(cursor, transfer);
        mTable4Storage.Transfer(cursor, transfer);
        mAuxiliaryTable.Transfer(cursor, transfer);
        mExtendedTable.Transfer(cursor, transfer);
        mValueBank->Transfer(cursor, transfer);
        ImportPrimaryTableStorage();
        TransferSectionMarker(cursor, transfer);
    }
    if (SelectTransferSection(sections, SECTION_SEASON, copySections, transfer)) {
        mPairedRows[kTeamLevelMajor]->Transfer(cursor, transfer);
        mPairedRows[kTeamLevelAAA]->Transfer(cursor, transfer);
        mPairedRows[kTeamLevelAA]->Transfer(cursor, transfer);
        mPairedRows[kTeamLevelA]->Transfer(cursor, transfer);
        mLinkRows->Transfer(cursor, transfer);
        mCompactRows->Transfer(cursor, transfer);
        mEmailInbox->Transfer(cursor, transfer);
        TransferSectionMarker(cursor, transfer);
        TransferDatabaseScalarStore(mScalarStore, cursor, transfer);
        TransferSectionMarker(cursor, transfer);
    }
    if (SelectTransferSection(sections, SECTION_SCHEDULES, copySections, transfer)) {
        fn_8052C520(mPairedRows[kTeamLevelMajor], cursor, transfer);
        fn_8052C520(mPairedRows[kTeamLevelAAA], cursor, transfer);
        fn_8052C520(mPairedRows[kTeamLevelAA], cursor, transfer);
        fn_8052C520(mPairedRows[kTeamLevelA], cursor, transfer);
        TransferSectionMarker(cursor, transfer);
    }
    if (SelectTransferSection(sections, SECTION_OWNER_FINANCES, copySections, transfer)) {
        mOwnerFinances->Transfer(cursor, transfer);
        TransferSectionMarker(cursor, transfer);
    }
    if (SelectTransferSection(sections, SECTION_OWNER_STADIUM, copySections, transfer)) {
        mOwnerStadium->Transfer(cursor, transfer);
        TransferSectionMarker(cursor, transfer);
    }
    if (SelectTransferSection(sections, SECTION_LABELS, copySections, transfer)) {
        TransferDatabaseLabelRows(mLabelRows, cursor, transfer);
        TransferSectionMarker(cursor, transfer);
    }
    if (SelectTransferSection(sections, SECTION_PROFILE_HEADERS, copySections, transfer)) {
        fn_805A0270(mRows, cursor, transfer);
        TransferSectionMarker(cursor, transfer);
        if (transfer.GetMode() == 0 && transfer.GetSkipCopy() == 0 && sections != MENU_SECTIONS)
            ClearStoredRowDirty(mRows->GetSavedRow());
    }
    if (SelectTransferSection(sections, SECTION_PROFILES, copySections, transfer)) {
        TransferDatabaseStoredRows(mRows, cursor, transfer);
        TransferSectionMarker(cursor, transfer);
        if (transfer.GetMode() == 0 && transfer.GetSkipCopy() == 0 && sections != MENU_SECTIONS)
            mRows->ClearDirty();
    }
    if (SelectTransferSection(sections, SECTION_PLAYER_YEARS, copySections, transfer)) {
        mNodeTreeOwner->Transfer(cursor, transfer);
        TransferSectionMarker(cursor, transfer);
    }

    unsigned int used = cursor - buffer;
    if (transfer.GetMode() == 0) {
        // The size that the file was written with is read, but nothing compares it.
        unsigned int saved = 0;
        CopySize(&saved, cursor, sizeof(saved));
    } else {
        CopySize(cursor, &used, sizeof(used));
    }
    if (transfer.GetMode() == 0 && transfer.GetSkipCopy() == 0)
        UpdateUnlockedPlayers(GetSelectedStoredRow());
    return used;
}

// The room that each section takes in a saved file. The first is for both kinds of settings.
enum {
    SIZE_SETTINGS = 0x400,
    SIZE_ROSTERS = 0xE4C00,
    SIZE_SEASON = 0x3D800,
    SIZE_SCHEDULES = 0x1B5800,
    SIZE_LABELS = 0x400,
    SIZE_PROFILE_HEADERS = 0x800,
    SIZE_PROFILES = 0x2000,
    SIZE_PLAYER_YEARS = 0x64000,
    SIZE_OWNER_STADIUM = 0x400,
    SIZE_OWNER_FINANCES = 0x13400
};

// How much room the chosen sections take in a saved file.
unsigned int cDatabaseTableManager::GetTransferSize(unsigned int sections) const
{
    unsigned int size = 0;
    if (sections & SECTION_LARGER_SEASON)
        size = Max(GetTransferSize(DYNASTY_SECTIONS), GetTransferSize(OWNER_SECTIONS));
    if (sections & SECTION_SMALLER_SEASON)
        size += Min(GetTransferSize(DYNASTY_SECTIONS), GetTransferSize(OWNER_SECTIONS));
    if (sections & (SECTION_GAME_OPTIONS | SECTION_SETTINGS))
        size += SIZE_SETTINGS;
    if (sections & SECTION_ROSTERS)
        size += SIZE_ROSTERS;
    if (sections & SECTION_SEASON)
        size += SIZE_SEASON;
    if (sections & SECTION_SCHEDULES)
        size += SIZE_SCHEDULES;
    if (sections & SECTION_LABELS)
        size += SIZE_LABELS;
    if (sections & SECTION_PROFILE_HEADERS)
        size += SIZE_PROFILE_HEADERS;
    if (sections & SECTION_PROFILES)
        size += SIZE_PROFILES;
    if (sections & SECTION_PLAYER_YEARS)
        size += SIZE_PLAYER_YEARS;
    if (sections & SECTION_OWNER_STADIUM)
        size += SIZE_OWNER_STADIUM;
    if (sections & SECTION_OWNER_FINANCES)
        size += SIZE_OWNER_FINANCES;
    return size;
}
