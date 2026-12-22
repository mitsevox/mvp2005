// spline.h: a curve that tuning records hold and register with cTunables::AddParsable. Its code is
// in the unsplit game code (constructor 0x8033CCE0, Parse 0x8033CED8, destructor 0x8033CD28); EA's
// file for it is not known, so this header's path and every name in it are ours (evidence.tsv).
// Declarations only.
#ifndef SPLINE_H
#define SPLINE_H

#include "common/parsable.h"

// One spline sample, stored as three consecutive floats.
struct cSplinePoint {
    float mArgument;
    float mValue;
    float mTangent;
};

// A curve given as points, read from text that the tuning data supplies.
class cSpline : public cParsable {
public:
    cSpline();
    // Releases the current points and empties the curve.
    void Clear();
    // Reads the point count and the points from text, replacing any points held.
    virtual void Parse(const char* text, int size);
    virtual ~cSpline();
    // The curve's value at a point along it.
    float Evaluate(float argument);

private:
    // The height a fraction of the way from a point to the next.
    float EvaluateSegment(int point, float t);

    cSplinePoint* mPoints;  // 0x4 allocated with new[], mCount entries
    int mCount;             // 0x8
};

#endif
