// geometry.h: points against segments, lines and planes, and a factorial. The names, this file's too, are
// ours.
#ifndef CORELIB_GEOMETRY_H
#define CORELIB_GEOMETRY_H

#include "realcore/realmath.h"

// The zero 4-component vector.
extern const COORD4 gZeroCoord4;
// The axes as 4-component constants.
extern const COORD4 kUnitX4;
extern const COORD4 kUnitY4;
extern const COORD4 kUnitZ4;

// The product of the whole numbers up to n. It also prints a 1 to the standard output.
int Factorial(int n);

// The point on the segment from start to end that is nearest to point. time, if given, gets the
// value that goes with that place, between startTime and endTime.
COORD3 NearestPointOnSegment(const COORD3& start, const COORD3& end, const COORD3& point,
                             float startTime, float endTime, float* time);

// Finds where the path between two points goes through a plane, and when. Returns 0 when both
// points are on one side of it.
int FindSegmentPlaneCrossing(const COORD3& start, const COORD3& end, const cPlane& plane,
                             COORD3& point, float startTime, float endTime, float* time);

// How far the point is in front of the plane, below 0 behind it.
float SignedPlaneOffset(const COORD3& point, const cPlane& plane);

// The plane through a point, facing along normal, and the one through three points.
cPlane MakePlane(const COORD3& point, const COORD3& normal);
cPlane MakePlane(const COORD3& a, const COORD3& b, const COORD3& c);

// How far a point is from the endless line through two others. nearest gets the point on the line
// it is measured to.
float DistanceToLine(const COORD3& start, const COORD3& end, const COORD3& point, COORD3& nearest);

// The square of the distance between two segments. along and otherAlong get how far along each its
// nearest point is, from 0 to 1.
float SegmentDistanceSquared(const COORD3& start, const COORD3& end, const COORD3& otherStart,
                             const COORD3& otherEnd, float* along, float* otherAlong);

// How far a point is from a segment, along the ground or in three dimensions. squared asks for the
// square of the distance; between, if given, tells whether the nearest place is inside the segment
// and not one of its ends.
float DistanceToGroundSegment(const COORD3& point, const COORD3& start, const COORD3& end,
                              int squared, int* between);
float DistanceToSegment(const COORD3& point, const COORD3& start, const COORD3& end, int squared,
                        int* between);

#endif
