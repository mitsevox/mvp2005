#ifndef DATABASE_PACKING_H
#define DATABASE_PACKING_H

#include "common/database/databasedescriptorops.h"

// Makes a manager's row from its compact form.
DatabaseWideRowIndex::Row* UnpackDatabaseTable0Row(DatabaseWideRowIndex::Row* destination,
                                                   const DatabaseCompactIndexRow* source);

// Packs a selected primary row into the corresponding compact row format.
extern "C" {
DatabaseCompactIndexRow* PackDatabaseTable0Row(DatabaseCompactIndexRow* destination,
                                               const DatabaseWideRowIndex::Row* source);
DatabaseTable1StorageRow* PackDatabaseTable1Row(DatabaseTable1StorageRow* destination,
                                               const DatabaseTable1Index::Row* source);
DatabaseTable2StorageRow* PackDatabaseTable2Row(DatabaseTable2StorageRow* destination,
                                               const DatabaseTable2Index::Row* source);
DatabaseTable3StorageRow* PackDatabaseTable3Row(DatabaseTable3StorageRow* destination,
                                               const DatabaseTable3Index::Row* source);
DatabaseTable4StorageRow* PackDatabaseTable4Row(DatabaseTable4StorageRow* destination,
                                               const DatabaseTable4Index::Row* source);
}

#endif
