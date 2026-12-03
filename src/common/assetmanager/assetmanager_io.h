#ifndef ASSET_MANAGER_IO_H
#define ASSET_MANAGER_IO_H

#include "realcore/realsystem/mutex.h"

class cScene;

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
    char entryNames[7][5];
    char mUnknown35[3]; // State between entry names and the count.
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

// In progress. A scene supplies successive times for resource updates.
struct ResourcePoller {
    ResourcePoller(cScene* scene);

    float previousTime;
    float elapsedTime;
    cScene* scene;
    char mUnknown0C[0x28]; // Unmodeled resource update state after the scene.
};

// In progress. Stores the registered model tag values.
struct ResourceTagStore {
    struct Tag {
        char name[20];
        int value;
    };

    Tag tags[32];
    int count;
    char mUnknown304[0xF4]; // Unmodeled state following the tag count.
};

#endif
