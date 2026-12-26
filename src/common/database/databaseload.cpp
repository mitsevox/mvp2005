// databaseload.cpp: makes the game's database, fills it from the disc and moves it to and from saved
// games. The path and the names are ours (evidence.tsv).
#include "common/database/databasetablemanager.h"

#include "common/assetmanager/assetmanager.h"
#include "common/clamp.h"
#include "common/database/databaseemailkinds.h"
#include "common/database/databasepairedrows.h"
#include "common/database/databaserows.h"
#include "common/database/databasetree.h"
#include "common/database/databasetuningstorage.h"
#include "common/database/gamesettings.h"
#include "common/database/ownerfinances.h"
#include "common/database/ownerstadium.h"
#include "common/database/season.h"
#include "common/database/seasoncalendar.h"
#include "common/deleteandclear.h"
#include "common/frontend/fesettings.h"
#include "common/frontend/screens/fefrightbar.h"
#include "unk/platformruntime.h"

#include <string.h>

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

// The game's database.
cDatabaseTableManager* gDatabase = 0;

// Makes the database.
void cDatabaseTableManager::Create()
{
    if (!gDatabase)
        gDatabase = new ((cMemHeap*)0) cDatabaseTableManager;
}

// Deletes the database.
void cDatabaseTableManager::Destroy()
{
    DELETE_AND_CLEAR(gDatabase);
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
    if (gDatabase) {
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
    gDatabase = this;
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

// Discards the current tree before restoring its contents from the archive.
void cDatabaseTableManager::ReloadTreeArchive()
{
    mNodeTreeOwner->ResetTree();
    mNodeTreeOwner->LoadTreeArchive();
}

// Finds the auxiliary key with the given second payload value, or zero.
unsigned int cDatabaseTableManager::FindAuxiliaryKeyBySecondValue(int value) const
{
    return FindAuxiliaryDatabaseKeyByValue(mAuxiliaryTable.mState, value, 1);
}

// Finds the auxiliary key with the given first payload value, or zero.
unsigned int cDatabaseTableManager::FindAuxiliaryKeyByFirstValue(int value) const
{
    return FindAuxiliaryDatabaseKeyByValue(mAuxiliaryTable.mState, value, 0);
}

// Finds the extended key with the given second payload value, or zero.
unsigned int cDatabaseTableManager::FindExtendedKeyBySecondValue(int value) const
{
    return FindDatabaseKeyByValue(mExtendedTable.mState, value, 1);
}

// Finds the lookup key with the given first payload value, or zero.
unsigned int cDatabaseTableManager::FindLookupKeyByFirstValue(int value) const
{
    return FindDatabaseKeyByValue(mKeyLookupTable.mState, value, 0);
}

// Finds the lookup key with the given second payload value, or zero.
unsigned int cDatabaseTableManager::FindLookupKeyBySecondValue(int value) const
{
    return FindDatabaseKeyByValue(mKeyLookupTable.mState, value, 1);
}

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

// Resets both allocated collections together.
void cDatabaseTableManager::ClearLinkAndCompactRows()
{
    mLinkRows->Clear();
    mCompactRows->Clear();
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

// Allocates storage for the five primary tables before marking it active.
void cDatabaseTableManager::CreatePrimaryTableStorage()
{
    mTable0.DatabaseTable0PrimaryDescriptor::CreateStorage();
    mTable1.DatabaseTable1PrimaryDescriptor::CreateStorage();
    mTable2.DatabaseTable2PrimaryDescriptor::CreateStorage();
    mTable3.DatabaseTable3PrimaryDescriptor::CreateStorage();
    mTable4.DatabaseTable4PrimaryDescriptor::CreateStorage();
    mPrimaryStorageActive = 1;
}

// Rebuilds the active primary indexes while import scratch storage is available.
void cDatabaseTableManager::ImportPrimaryTableStorage()
{
    if (mPrimaryStorageActive == 1) {
        OpenNameList();
        mTable0.ClearRows();
        mTable0.ImportPrimaryRows(&mManagerTable);
        mTable0.ImportSecondaryRows(&mTable0Storage);
        mTable1.ClearRows();
        mTable1.ImportSecondaryRows(&mTable1Storage);
        mTable2.ClearRows();
        mTable2.ImportSecondaryRows(&mTable2Storage);
        mTable3.ClearRows();
        mTable3.ImportSecondaryRows(&mTable3Storage);
        mTable4.ClearRows();
        mTable4.ImportSecondaryRows(&mTable4Storage);
        CloseNameList();
    }
}

// Copies the active primary rows into their secondary storage.
void cDatabaseTableManager::PopulateSecondaryTableStorage()
{
    if (mPrimaryStorageActive == 1) {
        mManagerTable.ImportSelectedRows(&mTable0);
        mTable0Storage.PopulateFromPrimary(&mTable0);
        mTable1Storage.PopulateFromPrimary(&mTable1);
        mTable2Storage.PopulateFromPrimary(&mTable2);
        mTable3Storage.PopulateFromPrimary(&mTable3);
        mTable4Storage.PopulateFromPrimary(&mTable4);
    }
}

// Clears the active marker before releasing the five primary tables.
void cDatabaseTableManager::ReleasePrimaryTableStorage()
{
    mPrimaryStorageActive = 0;
    mTable0.DatabaseTable0PrimaryDescriptor::ReleaseStorage();
    mTable1.DatabaseTable1PrimaryDescriptor::ReleaseStorage();
    mTable2.DatabaseTable2PrimaryDescriptor::ReleaseStorage();
    mTable3.DatabaseTable3PrimaryDescriptor::ReleaseStorage();
    mTable4.DatabaseTable4PrimaryDescriptor::ReleaseStorage();
}

// Clears the rows in the five numbered secondary tables.
void cDatabaseTableManager::ClearSecondaryTableRows()
{
    mTable0Storage.DatabaseTable0SecondaryDescriptor::ClearRows();
    mTable1Storage.DatabaseTable1SecondaryDescriptor::ClearRows();
    mTable2Storage.DatabaseTable2SecondaryDescriptor::ClearRows();
    mTable3Storage.DatabaseTable3SecondaryDescriptor::ClearRows();
    mTable4Storage.DatabaseTable4SecondaryDescriptor::ClearRows();
}

// Selects an available section and disables copying when a nonzero copy mask omits it.
bool cDatabaseTableManager::SelectTransferSection(unsigned int sections, unsigned int section,
                                                  unsigned int copySections, DatabaseBufferTransfer& transfer)
{
    if (sections & section) {
        transfer.SetSkipCopy(copySections != 0 && (section & copySections) == 0);
        return true;
    }
    return false;
}

// Transfers the four-byte marker at the end of a database section.
void cDatabaseTableManager::TransferSectionMarker(char*& cursor, DatabaseBufferTransfer& transfer)
{
    unsigned int marker = 0xBEEFF00D;
    transfer.TransferBytes(cursor, &marker, sizeof(marker));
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
        mPairedRows[kTeamLevelMajor]->TransferText(cursor, transfer);
        mPairedRows[kTeamLevelAAA]->TransferText(cursor, transfer);
        mPairedRows[kTeamLevelAA]->TransferText(cursor, transfer);
        mPairedRows[kTeamLevelA]->TransferText(cursor, transfer);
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
        mRows->TransferProfile(cursor, transfer);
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

// Reserves archive memory for the selected transfer sections. Empty transfers need no buffer.
char* cDatabaseTableManager::AllocateTransferScratch(unsigned int* size, unsigned int sections)
{
    char* scratch = 0;
    if ((*size = GetTransferSize(sections)) != 0) {
        int heap = GetArchiveMemoryClassId(GetArchiveMemoryClass()) | 0x100;
        scratch = new ((cMemHeap*)heap) char[*size];
    }
    return scratch;
}

// Uses the same namespace separator as the database's stored keys.
extern "C" unsigned int HashScopedTableKey(const char* key, const char* scope)
{
    char qualified[128] = "";
    strcpy(qualified, scope);
    strcat(qualified, ",");
    strcat(qualified, key);
    return HashQualifiedTableKey(qualified, 0);
}

// Hashes a complete, NUL-terminated table key.
unsigned int HashTableKey(const char* text)
{
    return HashTableKey(text, 0);
}
