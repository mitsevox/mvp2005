#include "common/spline.h"

// Releases the point array when it is present and clears both ownership fields.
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
