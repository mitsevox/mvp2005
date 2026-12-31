// The part of a choice that every chooser shares, and the record of who chose together.
cChooseCache gChooseCache;

// The short form selects with the two optional inputs cleared.
int cChooser::Choose(cChoice* choice, cChooseContext* context, int b, int c)
{
    return Choose(choice, context, 0, b, c, 0);
}

// Finishes a choice. Where the chooser picked a container, the container's own choice takes its
// place. An animation listed twice is played once with both shares, and the one with the largest
// share goes first.
int cChooser::Finish(cChoice* choice, cChooseContext* context, int a, int b, int c, int d)
{
    cChoice result;
    cChoice picked;
    int count = choice->mAssetCount;
    int chosen = 1;
    int changed = 0;
    int i;
    int j;
    result = *choice;
    for (i = 0; chosen && i < count; ++i) {
        chosen = result.mAssets[i]->GetAsset()->Choose(&picked, context, a, b, c, d);
        if (picked.mAssetCount) {
            result.mAssets[i] = picked.mAssets[0];
            changed = 1;
            if (picked.mAssetCount > 1) {
                float weight = result.mWeights[i];
                result.mWeights[i] = picked.mWeights[0] * weight;
                for (j = 1; j < picked.mAssetCount; ++j) {
                    result.mAssets[result.mAssetCount] = picked.mAssets[j];
                    result.mWeights[result.mAssetCount] = picked.mWeights[j] * weight;
                    ++result.mAssetCount;
                }
            }
            if (picked.mFit.mHasTurn) {
                result.mFit.mHasTurn = 1;
                result.mFit.mTurnStart = picked.mFit.mTurnStart;
                result.mFit.mTurnEnd = picked.mFit.mTurnEnd;
                result.mFit.mTurn = picked.mFit.mTurn;
            }
            if (picked.mFit.mHasRate) {
                result.mFit.mHasRate = 1;
                result.mFit.mRateStart = picked.mFit.mRateStart;
                result.mFit.mRateEnd = picked.mFit.mRateEnd;
                result.mFit.mRate = picked.mFit.mRate;
            }
            if (picked.mFit.mHasOffset) {
                result.mFit.mHasOffset = 1;
                result.mFit.mOffsetStart = picked.mFit.mOffsetStart;
                result.mFit.mOffsetEnd = picked.mFit.mOffsetEnd;
                result.mFit.mOffset = picked.mFit.mOffset;
            }
        }
    }
    if (chosen) {
        if (changed)
            *choice = result;
        for (i = 0; i < choice->mAssetCount; ++i) {
            for (j = i + 1; j < choice->mAssetCount; ++j) {
                if (choice->mAssets[i]->GetAsset()->GetAnimation()->GetAnimName() ==
                    choice->mAssets[j]->GetAsset()->GetAnimation()->GetAnimName()) {
                    choice->mWeights[i] += choice->mWeights[j];
                    --choice->mAssetCount;
                    if (j < choice->mAssetCount) {
                        choice->mWeights[j] = choice->mWeights[choice->mAssetCount];
                        choice->mAssets[j] = choice->mAssets[choice->mAssetCount];
                        --j;
                    }
                }
            }
        }
        if (choice->mAssetCount > 1) {
            if (choice->mWeights[1] > choice->mWeights[0]) {
                cAnimAsset* asset = choice->mAssets[1]->GetAsset();
                float weight = choice->mWeights[1];
                choice->mAssets[1] = choice->mAssets[0];
                choice->mAssets[0] = asset;
                choice->mWeights[1] = choice->mWeights[0];
                choice->mWeights[0] = weight;
            }
            if (choice->mAssetCount > 2 && choice->mWeights[2] > choice->mWeights[0]) {
                cAnimAsset* asset = choice->mAssets[2]->GetAsset();
                float weight = choice->mWeights[2];
                choice->mAssets[2] = choice->mAssets[0];
                choice->mAssets[0] = asset;
                choice->mWeights[2] = choice->mWeights[0];
                choice->mWeights[0] = weight;
            }
        }
    }
    return chosen;
}

// A named animation may be stored directly or in a subcontainer.
cAnimAsset* cAnimAsset::Find(unsigned int nameHash)
{
    const char* typeName = "cAnimation";
    cAnimAsset* asset = (cAnimAsset*)cTunablesList::Get()->Find(typeName, nameHash);
    if (!asset) {
        typeName = "cSubContainer";
        asset = (cAnimAsset*)cTunablesList::Get()->Find(typeName, nameHash);
    }
    return asset;
}

// Only the owners need clearing.
cChooseCache::cChooseCache()
{
    for (int slot = 0; slot < ENTRY_COUNT; ++slot)
        mEntries[slot].mContext = 0;
}

// Looks up the partner stored at this owner's requested index.
cChooseContext* cChooseCache::Get(cChooseContext* context, int index)
{
    for (int slot = 0; slot < ENTRY_COUNT; ++slot) {
        if (mEntries[slot].mContext == context) {
            return mEntries[slot].mPartners[index];
        }
    }
    return 0;
}

// Reuses an owner's entry, takes an empty one, or replaces the first entry.
int cChooseCache::Remember(cChooseContext* context, int count, cChooseContext* const* partners)
{
    int selected = -1;
    int slot = 0;
    for (; slot < ENTRY_COUNT && selected < 0; ++slot) {
        if (mEntries[slot].mContext == context) {
            selected = slot;
        }
    }
    slot = 0;
    if (selected < 0) {
        for (; slot < ENTRY_COUNT && selected < 0; ++slot) {
            if (!mEntries[slot].mContext) {
                selected = slot;
            }
        }
        if (selected < 0) {
            selected = 0;
        }
    }
    for (int index = 0; index < count; ++index) {
        mEntries[selected].mPartners[index] = partners[index];
    }
    mEntries[selected].mCount = count;
    mEntries[selected].mContext = context;
    return 1;
}

// Releases the owner's entry for the next selection.
void cChooseCache::Forget(cChooseContext* context)
{
    for (int slot = 0; slot < ENTRY_COUNT; ++slot) {
        if (mEntries[slot].mContext == context) {
            mEntries[slot].mContext = 0;
        }
    }
}

// Checks each live entry for the partner and returns its owner.
cChooseContext* cChooseCache::FindOwner(cChooseContext* partner)
{
    for (int slot = 0; slot < ENTRY_COUNT; ++slot) {
        if (mEntries[slot].mContext) {
            for (int index = 0; index < mEntries[slot].mCount; ++index) {
                if (mEntries[slot].mPartners[index] == partner) {
                    return mEntries[slot].mContext;
                }
            }
        }
    }
    return 0;
}
