// choosecache.h: which players had their animation chosen together. Every name here is ours
// (evidence.tsv).
#ifndef GAMELIB_ANIMLIB_CHOOSECACHE_H
#define GAMELIB_ANIMLIB_CHOOSECACHE_H

class cChooseContext;

// Maps a chooser context to the partner context involved in its last selection.
struct cChooseCache {
    // Starts with no owner recorded.
    cChooseCache();
    // Reads one recorded partner or returns zero when the owner is absent.
    cChooseContext* Get(cChooseContext* context, int index);
    // Records the partner list for this owner. This build has room for one partner.
    int Remember(cChooseContext* context, int count, cChooseContext* const* partners);
    // Clears the record if it belongs to context.
    void Forget(cChooseContext* context);
    // Finds the owner that references a partner, if any.
    cChooseContext* FindOwner(cChooseContext* partner);

private:
    enum { ENTRY_COUNT = 1, PARTNER_COUNT = 1 };

    struct Entry {
        cChooseContext* mContext;
        cChooseContext* mPartners[PARTNER_COUNT];
        int mCount;
    };
    Entry mEntries[ENTRY_COUNT];
};

// The cache Init clears each player from.
extern cChooseCache gChooseCache;

#endif
