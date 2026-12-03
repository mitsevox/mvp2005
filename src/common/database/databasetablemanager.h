#ifndef DATABASE_TABLE_MANAGER_H
#define DATABASE_TABLE_MANAGER_H

class cDatabaseIndex;

// In progress. The count queries use the state pointer and its row count.
struct DatabaseTableState {
    char mUnknown00[4]; // Unresolved leading word.
    unsigned int mRowCount;
};

// In progress. Only the descriptor prefix is used by these queries.
struct DatabaseTableDescriptor {
    DatabaseTableState* mState;
    const void* mDispatchTable;
    cDatabaseIndex* mIndex;
};

// In progress. The constructor passes each descriptor at its fixed offset.
class cDatabaseTableManager {
public:
    unsigned int CountRows(int table) const;
    unsigned int GetRowKey(int table, int row) const;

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

    char mUnknown000[0x6C]; // Unresolved fields before the first counted table.
    DatabaseTableDescriptor mTable0;
    char mUnknown078[0x14]; // Rest of table 0's descriptor.
    DatabaseTableDescriptor mManagerTable;
    char mUnknown098[0x24]; // State before table 1's descriptor.
    DatabaseTableDescriptor mTable1;
    char mUnknown0C8[0x24]; // State before table 2's descriptor.
    DatabaseTableDescriptor mTable2;
    char mUnknown0F8[0x24]; // State before table 3's descriptor.
    DatabaseTableDescriptor mTable3;
    char mUnknown128[0x24]; // State before table 4's descriptor.
    DatabaseTableDescriptor mTable4;
};

#endif
