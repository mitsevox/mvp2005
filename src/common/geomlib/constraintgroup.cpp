// constraintgroup.cpp: removes collision results from a list and returns them to GeomLib.
// EA's path appears in Remove's assert at 0x802E0400. The map edges are open. The two routines
// that return records (0x802E04BC and 0x802E056C) are placed here before ShapeToGroup.
// The assert's __LINE__ value is EA's, set with #line.
#include "common/geomlib/constraintgroup.h"
#include "common/geomlib/geomlib.h"

// Unlinks a result without returning it to the pool.
bool GeomIntersectionList::Remove(GeomIntersection* result) {
#line 39 "/mvp2004/source/common/geomlib/constraintgroup.cpp"
    GEOM_ASSERT(result != 0);
    if (result->mPrev != 0)
        result->mPrev->mNext = result->mNext;
    else
        mHead = result->mNext;

    if (result->mNext != 0)
        result->mNext->mPrev = result->mPrev;
    else
        mTail = result->mPrev;

    --mCount;
    return true;
}

// Releases one rejected contact for a later intersection test to reuse.
bool GeomIntersectionList::Discard(GeomIntersection* result) {
    Remove(result);
    gGeomLib->ReturnResult(result);
    return true;
}

// Releases every contact when a caller is done with the results.
void GeomIntersectionList::Release() {
    if (mHead != 0) {
        gGeomLib->ReturnResults(mHead, mTail, mCount);
        mCount = 0;
        mTail = mHead = 0;
    }
}
