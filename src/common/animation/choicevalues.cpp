// choicevalues.cpp: the list of animations a matrix chooser places on a plane. The file name and
// its place in the animation object are provisional.
#include "common/ai/general/emotionmixer.h"
#include "gamelib/animlib/animinfo.h"
#include "common/animation/choicevalues.h"
#include "common/animation/chooser.h"
#include "gamelib/gamelib.h"
#include <cmath>
#include <stdlib.h>

cChoiceValueList::cChoiceValueList() {
    mCount = 0;
    mTriangleCount = 0;
    mAssetsResolved = 0;
    mEntries = 0;
    mFixedY = 0.0f;
    mLastX = 99999.0f;
    mTriangles = 0;
    mFixedX = 0.0f;
    mLastY = 99999.0f;
}

// Releases the parsed entries and the triangles.
cChoiceValueList::~cChoiceValueList()
{
    if (mCount) {
        mCount = 0;
        delete[] mEntries;
        mEntries = 0;
    }
    if (mTriangleCount) {
        mTriangleCount = 0;
        delete[] mTriangles;
        mTriangles = 0;
    }
}

// Reads the asset and its position after resolving the list's asset names.
int cChoiceValueList::GetEntry(int index, cAnimAsset** asset, float* x, float* y)
{
    ResolveAssets();
    if (index >= 0 && index < mCount) {
        *asset = mEntries[index].mpAsset->GetAsset();
        *x = mEntries[index].mX;
        *y = mEntries[index].mY;
        return 1;
    }
    return 0;
}

// Moves an entry along the first axis.
void cChoiceValueList::SetX(int index, float x) {
    mEntries[index].mX = x;
}

// Moves an entry along the second axis.
void cChoiceValueList::SetY(int index, float y) {
    mEntries[index].mY = y;
}

// An entry with a part missing stops the reading of entries, and no triangles are read after it.
void cChoiceValueList::Parse(const char* text, int size) {
    mAssetsResolved = 0;
    if (size) {
        const char* str;
        int len;
        const char* token;
        int tokenLen;
        int bad = 0;
        int i;

        len = size;
        str = text;
        SplitToken(&str, &len, '#', &token, &tokenLen);
        mCount = atoi(token);
        if (mEntries)
            delete[] mEntries;
        mEntries = new ((cMemHeap*)((unsigned int)cMemHeap::sMain | 0x100)) cChoiceValueEntry[mCount];
        for (i = 0; i < mCount && !bad; i++) {
            const char* name;
            int nameLen;
            const char* x;
            int xLen;
            const char* y;
            int yLen;
            SplitToken(&str, &len, ',', &name, &nameLen);
            SplitToken(&str, &len, ',', &x, &xLen);
            SplitToken(&str, &len, '#', &y, &yLen);
            if (nameLen && xLen && yLen) {
                mEntries[i].mNameHash = HashString(name, nameLen);
                mEntries[i].mX = mEntries[i].mParsedX = atof(x);
                mEntries[i].mY = mEntries[i].mParsedY = atof(y);
            } else
                bad = 1;
        }
        SplitToken(&str, &len, ',', &token, &tokenLen);
        mFixedX = atof(token);
        SplitToken(&str, &len, '#', &token, &tokenLen);
        mFixedY = atof(token);
        SplitToken(&str, &len, '#', &token, &tokenLen);
        mTriangleCount = atoi(token);
        if (mTriangles) {
            delete[] mTriangles;
            mTriangles = 0;
        }
        if (mTriangleCount) {
            mTriangles = new ((cMemHeap*)((unsigned int)cMemHeap::sMain | 0x100)) unsigned char[mTriangleCount * 3];
            unsigned char* corner = mTriangles;
            for (i = 0; i < mTriangleCount && !bad; i++) {
                const char* index;
                int indexLen;
                SplitToken(&str, &len, ',', &index, &indexLen);
                *corner++ = atoi(index);
                SplitToken(&str, &len, ',', &index, &indexLen);
                *corner++ = atoi(index);
                SplitToken(&str, &len, '#', &index, &indexLen);
                *corner++ = atoi(index);
            }
        }
    }
}

// Resolves the named assets once for this version of the list.
void cChoiceValueList::ResolveAssets()
{
    if (!mAssetsResolved) {
        for (int i = 0; i < mCount; ++i)
            mEntries[i].mpAsset = cAnimAsset::Find(mEntries[i].mNameHash);
        mAssetsResolved = 1;
    }
}

// Finds the entry nearest the point. Close enough to it, that animation plays alone. Otherwise the
// triangles at that entry are searched: one that holds the point blends its three animations, and
// failing that the nearest triangle side outside the point blends its two. The answer is kept and
// given again while the point stays the same.
int cChoiceValueList::Choose(cPlayer* player, float x, float y, cChoice* choice, int useParsedX,
                             int useParsedY) {
    float distance;
    float nearestDistance = 99999.0f;
    int nearest = 0;
    int result = 0;
    float dx;
    float dy;
    float entryX;
    float entryY;
    int i;

    if (player->mAnimFixed) {
        x = mFixedX;
        y = mFixedY;
    }
    ResolveAssets();
    if (mLastX == x && mLastY == y) {
        choice->mAssetCount = mLastCount;
        choice->mAssets[0] = mLastAssets[0];
        choice->mAssets[1] = mLastAssets[1];
        choice->mAssets[2] = mLastAssets[2];
        choice->mWeights[0] = mLastWeights[0];
        choice->mWeights[1] = mLastWeights[1];
        choice->mWeights[2] = mLastWeights[2];
        return 1;
    }
    mLastX = x;
    mLastY = y;

    for (i = 0; i < mCount; i++) {
        entryX = useParsedX ? mEntries[i].mParsedX : mEntries[i].mX;
        entryY = useParsedY ? mEntries[i].mParsedY : mEntries[i].mY;
        dx = entryX - x;
        dy = entryY - y;
        distance = dx * dx + dy * dy;
        if (distance < nearestDistance) {
            nearestDistance = distance;
            nearest = i;
        }
    }

    if (nearestDistance > 0.00001f && !mNearestOnly) {
        int next[3];
        float edgeX[3];
        float edgeY[3];
        float toPointX[3];
        float toPointY[3];
        unsigned char* triangle;
        int j = 0;

        dx = x - mEntries[nearest].mX;
        dy = y - mEntries[nearest].mY;
        next[0] = 1;
        next[1] = 2;
        next[2] = 0;

        for (j = 0, triangle = mTriangles; j < mTriangleCount; j++, triangle += 3) {
            if (triangle[0] == nearest || triangle[1] == nearest || triangle[2] == nearest) {
                float cross = -1.0f;
                for (i = 0; i < 3 && cross <= 0.0f; i++) {
                    edgeX[i] = mEntries[triangle[next[i]]].mX - mEntries[triangle[i]].mX;
                    edgeY[i] = mEntries[triangle[next[i]]].mY - mEntries[triangle[i]].mY;
                    toPointX[i] = x - mEntries[triangle[i]].mX;
                    toPointY[i] = y - mEntries[triangle[i]].mY;
                    cross = edgeX[i] * toPointY[i] - toPointX[i] * edgeY[i];
                }
                if (i == 3 && cross <= 0.0f) {
                    int crossings = 0;
                    float weights[3][2] = { 0.0f };
                    float crossingY[2];
                    float t;
                    int sides;
                    int side;

                    if (x < mEntries[triangle[1]].mX || edgeX[0] == 0.0f)
                        sides = 6;
                    else
                        sides = x < mEntries[triangle[2]].mX ? 3 : 5;
                    side = 1;
                    for (i = 0; i < 3; i++) {
                        if (sides & side) {
                            t = toPointX[i] / edgeX[i];
                            crossingY[crossings] = mEntries[triangle[i]].mY + t * edgeY[i];
                            weights[next[i]][crossings] += t;
                            weights[i][crossings] += 1.0f - t;
                            crossings++;
                        }
                        side <<= 1;
                    }
                    t = (y - crossingY[0]) / (crossingY[1] - crossingY[0]);
                    mLastX = x;
                    mLastY = y;
                    int count = 0;
                    for (i = 0; i < 3; i++) {
                        mLastAssets[count] = choice->mAssets[count] = mEntries[triangle[i]].mpAsset;
                        mLastWeights[count] = choice->mWeights[count] =
                            (1.0f - t) * weights[i][0] + t * weights[i][1];
                        if (mLastWeights[count] >= 0.01f)
                            count++;
                    }
                    mLastCount = count;
                    choice->mAssetCount = count;
                    return 1;
                }
            }
        }

        float nearestSide = 99999.0f;
        int found = 0;
        for (j = 0, triangle = mTriangles; j < mTriangleCount; j++, triangle += 3) {
            if (triangle[0] == nearest || triangle[1] == nearest || triangle[2] == nearest) {
                for (i = 0; i < 3; i++) {
                    float sideX;
                    float sideY;
                    float pointX = x - mEntries[triangle[i]].mX;
                    float pointY = y - mEntries[triangle[i]].mY;
                    sideX = mEntries[triangle[next[i]]].mX - mEntries[triangle[i]].mX;
                    sideY = mEntries[triangle[next[i]]].mY - mEntries[triangle[i]].mY;
                    float along = sideX * pointX + sideY * pointY;
                    if (along > 0.0f) {
                        float across = pointX * -sideY + pointY * sideX;
                        float lengthSquared = sideY * sideY + sideX * sideX;
                        float ratio = across / lengthSquared;
                        float sideDistance = across * ratio;
                        if (sideDistance < nearestSide && sideDistance < nearestDistance) {
                            float offsetY = ratio * sideX;
                            float footY = pointY - offsetY;
                            float offsetX = ratio * sideY;
                            float footX = pointX - offsetX;
                            float t = -1.0f;
                            if (abs(footY) > 0.001f) {
                                if (abs(footY) < abs(sideY))
                                    t = footY / sideY;
                            } else {
                                if (abs(footX) < abs(sideX))
                                    t = footX / sideX;
                            }
                            if (t >= 0.0f) {
                                nearestSide = sideDistance;
                                found = 1;
                                float amount = abs(t);
                                mLastAssets[0] = choice->mAssets[0] = mEntries[triangle[i]].mpAsset;
                                mLastWeights[0] = choice->mWeights[0] = 1.0f - amount;
                                mLastAssets[1] = choice->mAssets[1] = mEntries[triangle[next[i]]].mpAsset;
                                mLastWeights[1] = choice->mWeights[1] = amount;
                            }
                        }
                    }
                }
            }
        }
        if (found) {
            mLastCount = 2;
            choice->mAssetCount = 2;
            mLastX = x;
            mLastY = y;
            return 1;
        }
    } else
        result = 1;

    mLastCount = 1;
    choice->mAssetCount = 1;
    choice->mAssets[0] = mLastAssets[0] = mEntries[nearest].mpAsset;
    choice->mWeights[0] = mLastWeights[0] = 1.0f;
    return result;
}
