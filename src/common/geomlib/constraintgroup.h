// constraintgroup.h: the list the intersection tests put their results in.
// Name: EA's path string "/mvp2004/source/common/geomlib/constraintgroup.h" (Add's asserts). The
// asserts' __LINE__ values are EA's, set with #line.
#ifndef CONSTRAINTGROUP_H
#define CONSTRAINTGROUP_H

#include "common/geomlib/geom.h"

// This header's path in the asserts below: with the drive in the game's code, without it in the
// library's own (geomray.h).
#ifndef CONSTRAINTGROUP_PATH
#define CONSTRAINTGROUP_PATH "C:/mvp2004/source/common/geomlib/constraintgroup.h"
#endif

// The results of a round of intersection tests: the tests add what they find.
struct GeomIntersectionList {
    GeomIntersection* mHead;  // 0x00 the first result
    GeomIntersection* mTail;  // 0x04 the last result
    int mCount;               // 0x08 how many results the list holds

    GeomIntersectionList() {
        mCount = 0;
        mHead = 0;
        mTail = 0;
    }
    ~GeomIntersectionList() { Release(); }

    // Puts a filled-in result in the list, before the first one farther away.
    void Add(GeomIntersection* result) {
#line 114 CONSTRAINTGROUP_PATH
        GEOM_ASSERT(result != 0);
        GEOM_ASSERT(result->mMaterialA != 0);
        GEOM_ASSERT(result->mMaterialB != 0);
        GeomIntersection* next = mHead;
        if (next != 0) {
            while (next != 0 && result->mDistance >= next->mDistance)
                next = next->mNext;
            if (next != 0) {
                result->mPrev = next->mPrev;
                if (next->mPrev != 0)
                    next->mPrev->mNext = result;
                else
                    mHead = result;
                result->mNext = next;
                next->mPrev = result;
            } else {
                mTail->mNext = result;
                result->mPrev = mTail;
                result->mNext = 0;
                mTail = result;
            }
        } else {
            mTail = mHead = result;
            result->mNext = result->mPrev = 0;
        }
        ++mCount;
    }

    bool Remove(GeomIntersection* result);
    bool Discard(GeomIntersection* result);
    void Release();
};

#endif
