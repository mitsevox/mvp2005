#ifndef DATABASE_TABLE_MANAGER_H
#define DATABASE_TABLE_MANAGER_H

class cDatabaseIndex;
class DatabaseBufferTransfer;
class DatabaseNodeTreeOwner;
class DatabaseEmailInbox;
class cOwnerFinances;
class cOwnerStadium;
union DatabaseTreeAttachmentPayload;
class DatabasePairedRowArray;
class cTeamRivals;
class cHashTable;
class cGameSettings;
struct DatabaseStoredRow;
struct DatabaseStoredRowPayload;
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
    virtual void LoadFromText();
    virtual void PrepareSecondaryRows();
    virtual void ClearSecondaryRows();
    virtual void Transfer(char*& cursor, DatabaseBufferTransfer& transfer) = 0;
    virtual unsigned int FindFreeKey(unsigned int firstKey, cHashTable* excluded);
    virtual bool HasKey(unsigned int key) const;
    virtual int FindFirstValue(unsigned int key) const;
    void InsertKey(unsigned int key);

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

private:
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

private:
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

extern "C" cHashTable* fn_800A883C(const void* descriptor);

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

// In progress. The constructor passes each descriptor at its fixed offset.
class cDatabaseTableManager {
public:
    // The settings of the game being set up.
    cGameSettings* GetSavedGameOptions();
    // Writes the chosen sections to a buffer, or reads them back, as the transfer decides.
    void TransferSections(char* buffer, unsigned int size, unsigned int sections, int unk,
                          DatabaseBufferTransfer& transfer);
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
    int HasIndexedRowPairFirstWord(unsigned int key, unsigned int pairList, unsigned int word) const;
    void MergeTreeAttachmentKind1(int key, int attachmentKey, int relatedKey, const DatabaseTreeAttachmentPayload& payload);
    void MergeTreeAttachmentKind2(int key, int attachmentKey, int relatedKey, const DatabaseTreeAttachmentPayload& payload);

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
    DatabaseStoredRowPayload* GetStoredRowPayload(int row) const;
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
    void ClearPairedRows(int array);
    unsigned int AppendPairedRow(int array, unsigned int firstTag, unsigned int secondTag,
                                 int sortKey, int value, int flag);
    void MarkPairedRow(int array, unsigned int row);
    int UsesPairedRowFallback(int array) const;
    int GetPairedRowBoundaryKey() const;
    int GetPairedRowBoundaryValue() const;
    void GetPairedRowBoundary(int* sortKey, int* value) const;
    unsigned int FindPairedRowCodeBoundary(int array) const;
    unsigned int CountPairedRows(int array) const;
    int GetLastPairedRowIndex(int array) const;
    unsigned int GetPairedRowTag(unsigned int row, int element, int array) const;
    unsigned short GetPairedRowSortKey(unsigned int row, int array) const;
    unsigned int GetPairedRowHeaderValue(unsigned int row, int array) const;
    unsigned int GetPairedRowHeaderFlag(unsigned int row, int array) const;
    unsigned int GetPairedRowHeaderCode(unsigned int row, int array) const;
    int HasPairedRowHeaderCode(unsigned int row, int array) const;
    unsigned int CountLinkRows() const;
    void ClearLinkRows();
    void ClearLinkAndCompactRows();
    void CopyLinkRowHeader(unsigned int row, unsigned int* firstWord,
                           unsigned int* secondWord, unsigned short* tag) const;
    unsigned int CountLinkRowSectionValues(unsigned int row, unsigned int section) const;
    unsigned int GetLinkRowSectionValue(unsigned int row, unsigned int section, unsigned int index) const;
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

    unsigned char GetIndexedRowSectionIndex(unsigned int key, unsigned int section, unsigned int position) const;
    void SetIndexedRowSectionWord(unsigned int key, unsigned int section, unsigned int position, unsigned int word);
    unsigned int GetIndexedRowSequencePosition(unsigned int key) const;
    unsigned char GetIndexedRowWordCount(unsigned int key) const;
    int CountIndexedRowFirstListWords(unsigned int key) const;
    int CountIndexedRowSecondListWords(unsigned int key) const;
    int CountIndexedRowThirdListWords(unsigned int key) const;
    int CountIndexedRowFourthListWords(unsigned int key) const;
    void SetIndexedRowSectionMapping(unsigned int key, unsigned int section, unsigned int position, unsigned int mapping);
    unsigned int GetIndexedRowSectionMapping(unsigned int key, unsigned int section, unsigned int position) const;
    unsigned int GetIndexedRowTailWord(unsigned int key, unsigned int position) const;
    unsigned int GetIndexedRowPairFirstWord(unsigned int key, unsigned int group, unsigned int position) const;
    int GetIndexedRowSectionByteCapacity(unsigned int key, unsigned int section) const;
    int GetIndexedRowSectionMappingCapacity(unsigned int key, unsigned int section) const;
    int HasIndexedRowSectionWord(unsigned int key, unsigned int word, unsigned int section) const;
    int FindIndexedRowSectionMappedWord(unsigned int key, unsigned int word, unsigned int section, int* position) const;
    int HasIndexedRowSectionMappedWord(unsigned int key, unsigned int word, unsigned int section) const;
    void ResetIndexedRowSequenceCursors();
    unsigned int CountIndexedRowSequence(unsigned int key) const;
    unsigned int GetIndexedRowSequenceWord(unsigned int key, unsigned int position) const;
    unsigned char GetIndexedRowSequenceIndex(unsigned int key, unsigned int position) const;
    unsigned int GetIndexedRowCurrentWord(unsigned int key) const;
    unsigned char GetIndexedRowCurrentSequenceIndex(unsigned int key) const;
    void AppendIndexedRowSequenceWord(unsigned int key, unsigned int word);
    void SetIndexedRowSequenceWord(unsigned int key, unsigned int word, unsigned int position);
    void AdvanceIndexedRowSequence(unsigned int key);
    void SelectIndexedRowSequenceWord(unsigned int key, unsigned int word);
    int FindIndexedRowSequenceWord(unsigned int key, unsigned int word, int* position) const;
    bool HasIndexedRowSequenceWord(unsigned int key, unsigned int word) const;
    void AppendIndexedRowFirstListWord(unsigned int key, unsigned int word);
    int FindIndexedRowFirstListWord(unsigned int key, unsigned int word, int* position) const;
    int HasIndexedRowFirstListWord(unsigned int key, unsigned int word) const;
    int FindIndexedRowSecondListWord(unsigned int key, unsigned int word, int* position) const;
    int HasIndexedRowSecondListWord(unsigned int key, unsigned int word) const;
    int FindIndexedRowThirdListWord(unsigned int key, unsigned int word, int* position) const;
    int HasIndexedRowThirdListWord(unsigned int key, unsigned int word) const;
    int FindIndexedRowFourthListWord(unsigned int key, unsigned int word, int* position) const;
    int HasIndexedRowFourthListWord(unsigned int key, unsigned int word) const;
    void RemoveIndexedRowThirdListWord(unsigned int key, unsigned int word);
    bool HasIndexedRowWord(unsigned int word, unsigned int key) const;
    void RemoveIndexedRowWord(unsigned int key, unsigned int word);
    void ResetIndexedRow(unsigned int key, int keepPairs);
    int AppendIndexedRowTailWord(unsigned int key, unsigned int word);
    void RemoveIndexedRowTailWord(unsigned int key, unsigned int word);
    unsigned int CountIndexedRowTailWords(unsigned int key) const;
    void ClearIndexedRowTailWords(unsigned int key);
    int HasIndexedRowTailWord(unsigned int key, unsigned int word) const;
    int AppendIndexedRowPair(unsigned int key, unsigned int group, unsigned int firstWord, unsigned int secondWord);
    void RemoveIndexedRowPair(unsigned int key, unsigned int group, unsigned int firstWord);
    unsigned int CountIndexedRowPairs(unsigned int key, unsigned int group) const;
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

    struct IndexGroup {
        cDatabaseIndex* mIndex;
        cDatabaseIndex* mSubindexes[2];
    };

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
        IndexGroup mGroups[2];
        cDatabaseIndex* mTailIndex;
    };

    DatabaseEmailInbox* GetEmailInbox() { return mEmailInbox; }
    cOwnerFinances* GetOwnerFinances() { return mOwnerFinances; }
    cOwnerStadium* GetOwnerStadium() { return mOwnerStadium; }
    DatabasePairedRowArray* GetPairedRows(int array) { return mPairedRows[array]; }
    cTeamRivals* GetTeamRivals() { return mTeamRivals; }

private:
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

    char mUnknown000[4];                  // Unresolved word before the label store.
    DatabaseLabelRows* mLabelRows;        // 0x04
    DatabaseStoredRows* mRows;
    DatabasePairedRowArray* mPairedRows[4]; // 0x0C
    DatabaseLinkStore* mLinkRows;         // 0x1C
    DatabaseCompactRows* mCompactRows; // 0x20
    char mUnknown024[4]; // Unresolved word before the scalar store.
    DatabaseScalarStore* mScalarStore; // 0x28
    DatabaseEmailInbox* mEmailInbox; // 0x2C
    cOwnerFinances* mOwnerFinances; // 0x30
    cOwnerStadium* mOwnerStadium; // 0x34
    DatabaseIndexedDescriptorView mPayloadTable; // 0x38
    cDatabaseIndex* mSecondaryPayloadIndex; // 0x44
    DatabasePayloadStore* mPayloadStore;   // 0x48
    DatabaseIndexedDescriptorView mKeyLookupTable;
    DatabaseIndexedRowStore* mIndexedRows; // 0x58
    cDatabaseIndex* mLookupPairIndexes[2];
    cDatabaseIndex* mLookupTailIndex; // 0x64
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
    DatabaseIndexedDescriptorView mAuxiliaryTable;
    cDatabaseIndex* mAuxiliarySecondaryIndexes[2]; // 0x188
    IndexGroup mAuxiliaryGroups[2];
    cDatabaseIndex* mAuxiliarySlots[5];
    cDatabaseIndex* mAuxiliaryTailIndex;
    ExtendedDescriptor mExtendedTable; // 0x1C0
    DatabaseNodeTreeOwner* mNodeTreeOwner; // 0x1E8
    int mPrimaryStorageActive; // 0x1EC

public:
    int mUnk1F0; // 0x1F0 unknown use: 1 while a club's players are copied for a game
    float mSalaryBase; // 0x1F4 a salary is this plus the stored byte times the step
    float mSalaryStep; // 0x1F8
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

private:
    cDatabaseIndex* mIndex;
    cDatabaseIndex* mSecondaryIndexes[2];
    cDatabaseTableManager::IndexGroup mGroups[2];
    cDatabaseIndex* mSlots[5];
    cDatabaseIndex* mTailIndex;
};

extern cDatabaseTableManager* lbl_8061930C;

// Readers of the database whose bodies are not written yet. A key names a club or a player; a row is
// a place in a table; the statistics take a field, a level of play and, for the split ones, the
// opponent's hand.
extern "C" {
// A club's level of play (0 for the majors), its organization, and the set of statistics a level
// uses, for this season or the last.
int fn_80078A38(const cDatabaseTableManager* manager, unsigned int key);
unsigned int fn_80075948(const cDatabaseTableManager* manager, unsigned int key);
int fn_80084014(int level, int thisSeason);

// The players of a club: by place on the roster, in a saved batting order (as an ID, then as a
// roster index), at a position, and in the four relief roles.
int fn_8007F24C(const cDatabaseTableManager* manager, unsigned int key, unsigned char position);
unsigned int fn_8007DF5C(const cDatabaseTableManager* manager, unsigned int key, unsigned int section,
                         unsigned int position);
unsigned char fn_8007DFF4(const cDatabaseTableManager* manager, unsigned int key,
                          unsigned int section, unsigned int position);
int fn_8007DDC8(const cDatabaseTableManager* manager, unsigned int key, int section, int position);
unsigned int fn_8007E74C(const cDatabaseTableManager* manager, unsigned int key,
                         unsigned int position);
unsigned int fn_8007EA4C(const cDatabaseTableManager* manager, unsigned int key,
                         unsigned int position);
unsigned int fn_8007ED4C(const cDatabaseTableManager* manager, unsigned int key,
                         unsigned int position);
unsigned int fn_8007F04C(const cDatabaseTableManager* manager, unsigned int key,
                         unsigned int position);

// A player's row, his row as a pitcher (-1 when he is none), and whether he is a pitcher by trade.
int fn_8007A11C(const cDatabaseTableManager* manager, unsigned int key);
int fn_8007A168(const cDatabaseTableManager* manager, unsigned int key);
int fn_8007A270(const cDatabaseTableManager* manager, unsigned int key);

// Statistics by row: batting, pitching, then the same split by hand.
int fn_80073914(const cDatabaseTableManager* manager, int field, int row, int level);
int fn_80074FC8(const cDatabaseTableManager* manager, int field, int row, int level);
int fn_80074428(const cDatabaseTableManager* manager, int field, int row, int level, int split);
int fn_80075684(const cDatabaseTableManager* manager, int field, int row, int level, int split);

// Statistics by player: batting split by hand, its averages, batting, pitching, and pitching split
// by hand.
int fn_800739E0(const cDatabaseTableManager* manager, int field, int playerID, int level, int split);
float fn_80073C10(const cDatabaseTableManager* manager, int field, int playerID, int level,
                  int split);
int fn_80073710(const cDatabaseTableManager* manager, int field, int playerID, int level);
int fn_80074754(const cDatabaseTableManager* manager, int field, int playerID, int level);
float fn_800748D4(const cDatabaseTableManager* manager, int field, int playerID, int level);
int fn_80075094(const cDatabaseTableManager* manager, int field, int playerID, int level, int split);

// A rating with the player's current condition taken into account: one that depends on the
// opponent's hand, then a general one.
int fn_8007AE84(const cDatabaseTableManager* manager, int field, int row, int value);
int fn_8007AE38(const cDatabaseTableManager* manager, int field, int row, int value);

// For a player who is given by key: the general rating, how fresh he is (PLAYER_FRESHNESS), and the
// rating that depends on the opponent's hand.
int fn_8007AD34(const cDatabaseTableManager* manager, int field, unsigned int key, int value);
int fn_8007A984(const cDatabaseTableManager* manager, unsigned int key);
int fn_8007ADD0(const cDatabaseTableManager* manager, int field, unsigned int key, int value);

// The score of a game in one of the lists of paired rows, for its first or second club: the runs in
// one inning, then the runs, hits and errors of the whole game.
int fn_8007FC40(const cDatabaseTableManager* manager, unsigned int row, int element,
                unsigned char inning, int array);
int fn_8007FD2C(const cDatabaseTableManager* manager, unsigned int row, int element, int array);
int fn_8007FD54(const cDatabaseTableManager* manager, unsigned int row, int element, int array);
int fn_8007FD7C(const cDatabaseTableManager* manager, unsigned int row, int element, int array);

// Empties one of the four lists that follow the lists of paired rows.
void fn_800766B8(cDatabaseTableManager* manager, int array);

// Whether a player with this rated position can play a position, then the same for a player with a
// first and a second one.
int fn_8007668C(int position, int ratedPosition);
int fn_80076644(int position, int primaryPosition, int secondaryPosition);
}

extern "C" void ReadDatabaseCursorBytes(cDatabaseTableManager* manager, char*& cursor, void* bytes,
                                        unsigned int width);

#endif
