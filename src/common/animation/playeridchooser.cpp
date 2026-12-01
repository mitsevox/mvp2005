// playeridchooser.cpp: ICommonPlayerID and its list (playeridchooser.h). EA's file
// ("C:/mvp2004/source/common/animation/choosers/playeridchooser.cpp", its __FILE__); its code runs
// from the list's constructor (0x80270730). The __LINE__ values are EA's, set with #line.
// In progress: cSignatureChooser, the rest of this file (0x80270EE4..), is not written yet.
#include "common/animation/playeridchooser.h"
#include <stdlib.h>

#define SAFE_DELETE(p) if (p) { delete p; p = 0; }
#define SAFE_DELETE_ARRAY(p) if (p) { delete[] p; p = 0; }

cPlayerIDList::cPlayerIDList() {
    mNumIDs = 0;
    mNumDefaults = 0;
    mIDs = 0;
    mMatches = 0;
    mDefaults = 0;
    mResolved = 0;
}

cPlayerIDList::~cPlayerIDList() {
    if (mNumIDs) {
        SAFE_DELETE(mIDs);
        SAFE_DELETE(mMatches);
        SAFE_DELETE(mDefaults);
    }
}

// Two passes over the text: the first counts the entries, the second fills them in.
void cPlayerIDList::Parse(const char* text, int size) {
    mResolved = 0;
    if (!size)
        return;
    for (int pass = 0; pass < 2; pass++) {
        int len = size;
        const char* str = text;
        int count = 0;
        bool done = false;
        while (!done) {
            const char* name;
            int nameLen;
            const char* token;
            int tokenLen;
            SplitToken(&str, &len, ',', &name, &nameLen);
            SplitToken(&str, &len, ',', &token, &tokenLen);
            if (nameLen && tokenLen) {
                if (pass == 1) {
                    mIDs[count].mID = HashString(name, nameLen);
                    mIDs[count].mPlayerID = atoi(token);
                    if (mIDs[count].mPlayerID == 0) {
                        mDefaults[mNumDefaults] = count;
                        mNumDefaults++;
                    }
                }
                count++;
            } else
                done = true;
        }
        if (pass == 0) {
            SAFE_DELETE_ARRAY(mIDs);
            mIDs = new (gMainHeap) cPlayerIDEntry[count];
            SAFE_DELETE_ARRAY(mDefaults);
            mDefaults = new (gMainHeap) int[count];
            SAFE_DELETE_ARRAY(mMatches);
            mMatches = new (gMainHeap) int[count];
            mNumIDs = count;
        }
    }
}

bool cPlayerIDList::Get(int index, cAnimAsset** asset, int* playerID) {
    if (!mResolved) {
        for (int i = 0; i < mNumIDs; i++)
            mIDs[i].mAsset = cAnimAsset::Find(mIDs[i].mID);
        mResolved = 1;
    }
    if (index >= 0 && index < mNumIDs) {
        *asset = mIDs[index].mAsset;
        *playerID = mIDs[index].mPlayerID;
        return true;
    }
    return false;
}

// In progress: ICommonPlayerID::sName ("ICommonPlayerID", 0x8061E648) and sTypeId
// (HashString(sName, 0), 0x8068D578, set by the object's static initializer at 0x802AB61C) belong
// here; the object's .data and .bss are not split yet, so their definitions wait for that split.

ICommonPlayerID::ICommonPlayerID() : cChooser(sTypeId) {
}

void ICommonPlayerID::Register() {
    AddParsable("playerIDs", "sigids", &mIDs, 0);
}

ICommonPlayerID::~ICommonPlayerID() {
}

cTunables* ICommonPlayerID::Create() {
    return new (gMainHeap) ICommonPlayerID;
}

// With one entry it is the choice; otherwise the player's signature id picks among its own
// entries, or among the untagged ones when it has none.
void ICommonPlayerID::Choose(cChoice* choice, cChooseContext* context, int a, int b, int c,
                             int d) {
    cPlayerIDList* ids = &mIDs;
    int count = ids->mNumIDs;
    cAnimAsset* asset;
    int playerID;
    choice->mKind = 1;
    if (count) {
        if (count == 1) {
            ids->Get(0, &asset, &playerID);
        } else {
            cPlayer* player = context->GetPlayer();
            int signature = player->mRatings.Get(0x20);
            int matches;
            if (signature && (matches = FindMatches(count, signature)))
                asset = PickMatch(player->mScene, matches);
            else
                asset = PickDefault(player->mScene, count);
        }
    } else {
        choice->mKind = count;
        asset = 0;
        playerID = count;
    }
    choice->mAsset = asset;
    choice->mBlend = 1.0f;
    Finish(choice, context, a, b, c, d);
}

int ICommonPlayerID::FindMatches(int count, int playerID) {
    int matches = 0;
    for (int i = 0; i < count; i++) {
        cPlayerIDList* ids = &mIDs;
        cAnimAsset* asset;
        int id;
        ids->Get(i, &asset, &id);
        if (id == playerID)
            ids->mMatches[matches++] = i;
    }
    return matches;
}

cAnimAsset* ICommonPlayerID::PickDefault(cScene* scene, int count) {
    cPlayerIDList* ids = &mIDs;
    int defaults = ids->mNumDefaults;
    cAnimAsset* asset = 0;
    int playerID;
    if (defaults == 0)
#line 292 "C:/mvp2004/source/common/animation/choosers/playeridchooser.cpp"
        ids->Get(scene->mRandom->Random(count, __FILE__, __LINE__), &asset, &playerID);
    if (defaults == 1)
        ids->GetDefault(0, &asset, &playerID);
    if (defaults > 1)
#line 301
        ids->GetDefault(scene->mRandom->Random(defaults, __FILE__, __LINE__), &asset, &playerID);
    return asset;
}

cAnimAsset* ICommonPlayerID::PickMatch(cScene* scene, int count) {
    cAnimAsset* asset = 0;
    int playerID;
    if (count == 1)
        mIDs.GetMatch(0, &asset, &playerID);
    if (count > 1)
#line 325
        mIDs.GetMatch(scene->mRandom->Random(count, __FILE__, __LINE__), &asset, &playerID);
    return asset;
}
