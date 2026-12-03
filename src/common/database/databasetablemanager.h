#ifndef DATABASE_TABLE_MANAGER_H
#define DATABASE_TABLE_MANAGER_H

// In progress. The count queries use the state pointer and its row count.
struct DatabaseTableState {
    char mUnknown00[4]; // Unresolved leading word.
    unsigned int mRowCount;
};

// Only the descriptor's leading state pointer is used by these queries.
struct DatabaseTableDescriptor {
    DatabaseTableState* mState;
};

// In progress. The constructor passes each descriptor at its fixed offset.
class cDatabaseTableManager {
public:
    unsigned int CountRows(int table) const;

private:
    unsigned int CountTable0Rows() const;
    unsigned int CountManagerRows() const;
    unsigned int CountTable1Rows() const;
    unsigned int CountTable2Rows() const;
    unsigned int CountTable3Rows() const;
    unsigned int CountTable4Rows() const;

    char mUnknown000[0x6C]; // Unresolved fields before the first counted table.
    DatabaseTableDescriptor mTable0;
    char mUnknown070[0x1C]; // Rest of table 0's descriptor.
    DatabaseTableDescriptor mManagerTable;
    char mUnknown090[0x2C]; // State before table 1's descriptor.
    DatabaseTableDescriptor mTable1;
    char mUnknown0C0[0x2C]; // State before table 2's descriptor.
    DatabaseTableDescriptor mTable2;
    char mUnknown0F0[0x2C]; // State before table 3's descriptor.
    DatabaseTableDescriptor mTable3;
    char mUnknown120[0x2C]; // State before table 4's descriptor.
    DatabaseTableDescriptor mTable4;
};

#endif
