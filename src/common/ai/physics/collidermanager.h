// collidermanager.h: what keeps the players apart. The file name and every name here are ours; the code
// is in collider.cpp.
#ifndef COLLIDERMANAGER_H
#define COLLIDERMANAGER_H

#include "common/animation/animclient.h"

class cPlayer;
class cTPScene;

// Keeps players from walking through each other: when two are too close, it moves the one that
// matters less.
class cColliderManager : public cAnimClient {
public:
    cColliderManager(cTPScene* scene);
    virtual ~cColliderManager() {}
    virtual void UpdateFrame();
    virtual void Update() {}
    virtual void RefreshClient();
    // Forgets the players.
    virtual void Clear();

    void Reset();

    struct cEntry {
        cPlayer* mPlayer;       // 0x0
        int mRank;              // 0x4 who stays: the higher of the two
        float mDistance;        // 0x8 from home plate, in inches
        int mCanOverlap;        // 0xC left alone for now
    };

    // The players in the scene, from the nearest to home plate to the farthest, for others to read.
    class cEntryList {
    public:
        cEntryList(const cEntry* entries) : mEntries(entries) {}
        cPlayer* GetPlayer(int i) const { return mEntries[i].mPlayer; }
        float GetDistance(int i) const { return mEntries[i].mDistance; }

    private:
        const cEntry* mEntries;
    };

    int GetCount() const { return mCount; }
    cEntryList GetEntries() const { return cEntryList(mEntries); }

private:
    enum { kMaxPlayers = 60 };

    void AddPlayer(cPlayer* player, int isBatting);
    void MeasurePlayers();
    void AddPlayers();
    static int CompareDistances(const void* left, const void* right);

    cTPScene* mScene;           // 0x24
    cEntry mEntries[kMaxPlayers]; // 0x28
    int mCount;                 // 0x3E8
};

#endif
