// hermitecurve.h: a curve in space through up to four points, given with the direction it has at each.
// Players run along one. Its code is in src/common/curves.cpp; names are ours (evidence.tsv).
#ifndef HERMITECURVE_H
#define HERMITECURVE_H

#include "common/parsable.h"
#include "realcore/realmath.h"

class cFloatColor;
class cTPScene;

// A height between two others at a fraction of the way, from the slope at each end.
float InterpolateCubicHermite(float left, float right, float leftTangent, float rightTangent,
                              float t);

// A curve between two heights, from its slope at each end.
class CubicHermiteSegment {
public:
    void Set(float left, float right, float leftTangent, float rightTangent);
    void Get(float& left, float& right, float& leftTangent, float& rightTangent) const;
    float Evaluate(float t) const;
    float EvaluateDerivative(float t) const;
    float EvaluateSecondDerivative(float t) const;

private:
    float mLeft;
    float mRight;
    float mLeftTangent;
    float mRightTangent;
};

class VectorHermiteCurve {
public:
    void Reset(float relativeTolerance);
    COORD3 EvaluatePosition(float t) const;
    COORD3 EvaluateDerivative(float t) const;
    COORD3 EvaluateSecondDerivative(float t) const;
    void AppendPoint(const COORD3& point, const COORD3& tangent);
    void AppendCurve(const VectorHermiteCurve& curve);
    int SelectSegment(float* parameter) const;
    float Advance(int* found, float start, float distance);
    float FindDistance(float start, float distance);
    float GetLength(int unused, float start);
    float FindClosest(const COORD3& point, float start, float unused);
    float GetCurvature(int isSigned, float t);
    void Draw(cTPScene* scene, const cFloatColor& colour, float start, float size);

private:
    int mPointCount;
    CubicHermiteSegment mX[3];
    CubicHermiteSegment mY[3];
    CubicHermiteSegment mZ[3];
    COORD3 mLastPoint;
    COORD3 mLastTangent;
    float mPreviousSearchStep;
    float mRelativeTolerance;
    float mMaxDistanceRatioSquared;
    float mMinDistanceRatioSquared;
};

// Three numbers of a tuning record. No object of the class is made.
class cParsedNumbers : public cParsable {
public:
    virtual void Parse(const char* text, int size);
    virtual ~cParsedNumbers() {}

private:
    float mUnk4;
    float mUnk8;
    float mUnkC;
};

#endif
