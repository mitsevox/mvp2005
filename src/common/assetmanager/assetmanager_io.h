#ifndef ASSET_MANAGER_IO_H
#define ASSET_MANAGER_IO_H

#include "realcore/realsystem/mutex.h"

// Each access to the resource read error is protected by the adjoining lock.
struct ResourceReadStatus {
    int error;
    MUTEX mutex;

    int GetError()
    {
        MUTEX* lock = &mutex;
        MUTEX_lock(lock);
        int value = error;
        MUTEX_unlock(lock);
        return value;
    }
};

// In progress. The archive queries establish the 0x3C stride.
struct ResourceArchiveRecord {
    char* data;
    char* buffer;
    char path[10];
    char mUnknown12[0x26]; // Shape-name storage and remaining record state.
    int count;
};

// In progress. Group searches match an identifier and an array of assigned entries.
struct ResourceLoadGroup {
    int id;
    int stamp;
    int count;
    int entries[7];
    char* buffer;
    char path[12];
};

// The archive cache keeps fixed tables of records and load groups.
struct ResourceArchiveCache {
    ResourceArchiveCache();

    ResourceArchiveRecord records[132];
    ResourceLoadGroup groups[20];
    int stamp;
    int bufferPoolReady;
};

#endif
