// playeridchooser.cpp: ICommonPlayerID, cSignatureChooser and their lists (playeridchooser.h).
// EA's file ("C:/mvp2004/source/common/animation/choosers/playeridchooser.cpp", its __FILE__);
// its code runs from the first list's constructor (0x80270730) to the end of the second list's
// Parse (0x80271748). The __LINE__ values are EA's, set with #line.
#include "common/animation/playeridchooser.h"
#include "common/ai/batter/batterai.h"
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
int ICommonPlayerID::Choose(cChoice* choice, cChooseContext* context, int a, int b, int c,
                            int d) {
    cPlayerIDList* ids = &mIDs;
    int count = ids->mNumIDs;
    cAnimAsset* asset;
    int playerID;
    choice->mAssetCount = 1;
    if (count) {
        if (count == 1) {
            ids->Get(0, &asset, &playerID);
        } else {
            cPlayer* player = context->GetPlayer();
            int signature = player->Get(0x20);
            int matches;
            if (signature && (matches = FindMatches(count, signature)))
                asset = PickMatch(player->mScene, matches);
            else
                asset = PickDefault(player->mScene, count);
        }
    } else {
        choice->mAssetCount = 0;
        asset = 0;
        playerID = 0;
    }
    choice->mAssets[0] = asset;
    choice->mWeights[0] = 1.0f;
    return Finish(choice, context, a, b, c, d);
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

cAnimAsset* ICommonPlayerID::PickDefault(cTPScene* scene, int count) {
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

cAnimAsset* ICommonPlayerID::PickMatch(cTPScene* scene, int count) {
    cAnimAsset* asset = 0;
    int playerID;
    if (count == 1)
        mIDs.GetMatch(0, &asset, &playerID);
    if (count > 1)
#line 325
        mIDs.GetMatch(scene->mRandom->Random(count, __FILE__, __LINE__), &asset, &playerID);
    return asset;
}

// In progress: cSignatureChooser::sName ("cSignatureChooser", 0x8061E64C) belongs here; the
// object's .data is not split yet, so its definition waits for that split.

cSignatureChooser::cSignatureChooser() : cChooser(0x29505A6D), mList(1) {
    mResolved = 0;
}

void cSignatureChooser::Register() {
    AddEnum("sigtype", &mType, "Batting,Pitching,Fielding,HRToFirstCelebration,PowerSwing,BodyType");
    AddParsable("playerIDs", "sigids", &mList, 0);
}

cSignatureChooser::~cSignatureChooser() {
}

cTunables* cSignatureChooser::Create() {
    return new (gMainHeap) cSignatureChooser;
}

// Power swings and body types are chosen again with 3 as Choose's first number.
int cSignatureChooser::ChooserSlot13(cChoice* choice, cChooseContext* context) {
    if (mType == SIG_POWERSWING || mType == SIG_BODYTYPE)
        return Choose(choice, context, 3, 0, 0, 0);
    return 0;
}

// The player's signature id of the chooser's kind picks the animation: from the ratings, from
// fixed ids when the scene's kind is 1, or for power swings from the scene's situation.
int cSignatureChooser::Choose(cChoice* choice, cChooseContext* context, int a, int b, int c,
                              int d) {
    cSignatureList* list = &mList;
    int count = list->mCount;
    cAnimAsset* asset;
    choice->mAssetCount = 1;
    if (count) {
        if (!mResolved) {
            mResolved = 1;
            list->Resolve(0x75A812E8);
            list->Resolve(0x935DD095);
        }
        if (count == 1) {
            asset = list->GetAt(0);
        } else {
            cPlayer* player = context->GetPlayer();
            cTPScene* scene = player->mScene;
            int signature = 0;
            int fixed = 0;
            int fixedBatting = 0;
            int fixedPitching = 0;
            if (scene->mMode == 1) {
                fixedBatting = player->mFixedBattingSignature;
                fixed = 1;
                fixedPitching = player->mFixedPitchingSignature;
            }
            int type = mType;
            if (type == SIG_PITCHING) {
                if (!fixed)
                    signature = player->mPitchingSignature;
                else {
                    signature = fixedPitching;
                    if (signature < 0)
                        signature = 0;
                }
            } else if (!fixed) {
                if (type == SIG_HRTOFIRSTCELEBRATION) {
                    int id = player->Get(0x20);
                    if (!player->GetSpecialSignature(&signature))
                        signature = id;
                } else if (type == SIG_POWERSWING) {
                    if (scene->mUnk700->mUnk3A4->mSwing.mSwingClass == 5) {
                        if (player->SceneSlot4())
                            signature = 3;
                        else
                            signature = 4;
                    } else {
                        int stance = 0;
                        if (player->mInt708 <= 1)
                            stance = player->Get(0x21);
                        if (stance == 14)
                            signature = 2;
                        else
                            signature = player->Get(0x20);
                    }
                } else {
                    int attribute = 0x21;
                    if (type == SIG_BATTING)
                        attribute = 0x21;
                    else if (type == SIG_BODYTYPE)
                        attribute = 0x2E;
                    if (player->mInt708 <= 1)
                        signature = player->Get(attribute);
                    else
                        signature = 0;
                }
                if (mType == SIG_BODYTYPE)
                    signature = 0;
            } else if (type == SIG_BATTING)
                signature = fixedBatting >= 0 ? fixedBatting : 0;
            else
                signature = 0;
            asset = list->Get(signature);
        }
    } else {
        choice->mAssetCount = 0;
        asset = 0;
    }
    choice->mAssets[0] = asset;
    choice->mWeights[0] = 1.0f;
    return Finish(choice, context, a, b, c, d);
}

cSignatureList::cSignatureList(int hashNames) {
    mCapacity = 0;
    mIDs = 0;
    mNames = 0;
    mAssets = 0;
    mCount = 0;
    mHashNames = hashNames;
}

cSignatureList::~cSignatureList() {
    mIDs = 0;
    mAssets = 0;
    SAFE_DELETE(mNames);
}

// A binary search over the sorted ids.
bool cSignatureList::Search(signed char id, int* index) {
    int high = mCount - 1;
    int low = 0;
    *index = low;
    while (high >= low) {
        *index = (high + low + 1) >> 1;
        if (id == mIDs[*index])
            return true;
        if (id > mIDs[*index])
            low = *index + 1;
        else
            high = *index - 1;
    }
    *index = (high + low + 1) >> 1;
    return false;
}

void cSignatureList::Insert(unsigned char id, unsigned int name) {
    int index;
    if (!Search(id, &index)) {
        for (int i = mCount - 1; i >= index; i--) {
            mIDs[i + 1] = mIDs[i];
            mNames[i + 1] = mNames[i];
        }
        mIDs[index] = id;
        mNames[index] = name;
        mCount++;
    }
}

void cSignatureList::Resolve(unsigned int typeId) {
    cTunablesList* records = cTunablesList::Get();
    for (int i = 0; i < mCount; i++) {
        cAnimAsset* asset = (cAnimAsset*)records->Find(typeId, mNames[i], 0);
        if (asset)
            mAssets[i] = asset;
    }
}

cAnimAsset* cSignatureList::Get(unsigned char id) {
    int index;
    cAnimAsset* asset;
    if (Search(id, &index))
        asset = mAssets[index];
    else
        asset = mAssets[0];
    return asset;
}

cAnimAsset* cSignatureList::GetAt(int index) {
    return mAssets[index];
}

// Two passes over the text: the first counts the entries and makes room, the second adds them.
void cSignatureList::Parse(const char* text, int size) {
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
            if (tokenLen && nameLen) {
                if (pass == 1) {
                    unsigned int value;
                    if (mHashNames)
                        value = HashString(name, nameLen);
                    else
                        value = atoi(name);
                    Insert(atoi(token), value);
                }
                count++;
            } else
                done = true;
        }
        if (pass == 0) {
            mCount = 0;
            mCapacity = count;
            mIDs = new (gMainHeap) signed char[mCapacity * 9];
            SAFE_DELETE(mNames);
            mNames = (unsigned int*)mIDs;
            mAssets = (cAnimAsset**)(mNames + mCapacity);
            mIDs = (signed char*)(mAssets + mCapacity);
        }
    }
}
