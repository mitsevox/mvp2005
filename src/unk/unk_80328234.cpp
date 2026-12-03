#include "common/spline.h"
#include "realcore/realmath.h"

// Releases and clears the point array when the count is nonzero and the array is present.
void cSpline::Clear()
{
    if (mCount && mPoints) {
        delete[] mPoints;
        mCount = 0;
        mPoints = 0;
    }
}

// Interpolates between two scalar endpoints using their tangent values.
float InterpolateCubicHermite(float left, float right, float leftTangent, float rightTangent, float t)
{
    float t2 = t * t;
    float t3 = t2 * t;
    return (t3 + t3 - 3.0f * t2 + 1.0f) * left +
           (-2.0f * t3 + 3.0f * t2) * right +
           (t3 - (t2 + t2) + t) * leftTangent +
           (t3 - t2) * rightTangent;
}

class CubicHermiteSegment {
public:
    void Set(float left, float right, float leftTangent, float rightTangent);
    void Get(float& left, float& right, float& leftTangent, float& rightTangent) const;
    float Evaluate(float t) const;

private:
    float mLeft;
    float mRight;
    float mLeftTangent;
    float mRightTangent;
};

// Stores the segment's two endpoint values followed by their two tangents.
void CubicHermiteSegment::Set(float left, float right, float leftTangent, float rightTangent)
{
    mLeft = left;
    mRight = right;
    mLeftTangent = leftTangent;
    mRightTangent = rightTangent;
}

// Returns the segment's endpoint values and tangents through four outputs.
void CubicHermiteSegment::Get(float& left, float& right, float& leftTangent, float& rightTangent) const
{
    left = mLeft;
    right = mRight;
    leftTangent = mLeftTangent;
    rightTangent = mRightTangent;
}

// Evaluates the segment at its local parameter.
float CubicHermiteSegment::Evaluate(float t) const
{
    float result;
    float t2 = t * t;
    float t3 = t2 * t;
    result = mLeft + t * mLeftTangent
           - t2 * (3.0f * (mLeft - mRight) + (mLeftTangent + mLeftTangent) + mRightTangent)
           + t3 * ((mLeft - mRight) + (mLeft - mRight) + mLeftTangent + mRightTangent);
    return result;
}

class VectorHermiteCurve {
public:
    void Reset(float relativeTolerance);
    COORD3 EvaluatePosition(float t) const;
    void AppendPoint(const COORD3& point, const COORD3& tangent);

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

// Selects a segment and rewrites the parameter in its local interval.
extern "C" int fn_8033D79C(const VectorHermiteCurve* curve, float* parameter);

// Empties the curve and initializes the relative bounds for its distance search.
void VectorHermiteCurve::Reset(float relativeTolerance)
{
    mPointCount = 0;
    mPreviousSearchStep = 0.0f;
    mRelativeTolerance = relativeTolerance;
    mMaxDistanceRatioSquared = (1.0f + relativeTolerance) * (1.0f + relativeTolerance);
    mMinDistanceRatioSquared = (1.0f - relativeTolerance) * (1.0f - relativeTolerance);
}

// Evaluates all three components at the segment parameter for t. The curve needs at least one segment.
COORD3 VectorHermiteCurve::EvaluatePosition(float t) const
{
    float parameter = t;
    int segment = fn_8033D79C(this, &parameter);
    COORD3 point;
    point.x = mX[segment].Evaluate(parameter);
    point.y = mY[segment].Evaluate(parameter);
    point.z = mZ[segment].Evaluate(parameter);
    return point;
}

// Appends an endpoint and tangent. The caller supplies at most four points, spanning three segments.
void VectorHermiteCurve::AppendPoint(const COORD3& point, const COORD3& tangent)
{
    if (mPointCount > 0) {
        mX[mPointCount - 1].Set(mLastPoint.x, point.x, mLastTangent.x, tangent.x);
        mY[mPointCount - 1].Set(mLastPoint.y, point.y, mLastTangent.y, tangent.y);
        mZ[mPointCount - 1].Set(mLastPoint.z, point.z, mLastTangent.z, tangent.z);
    }
    mLastPoint = point;
    mLastTangent = tangent;
    ++mPointCount;
}
