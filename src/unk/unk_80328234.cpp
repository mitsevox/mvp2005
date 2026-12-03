#include "common/spline.h"
#include "gamelib/gamelib.h"
#include "realcore/realmath.h"
#include "realcore/realmem.h"

extern int lbl_8061B88C;

// Byte counts maintained by the platform heap sampler.
extern unsigned int lbl_80621588;
extern unsigned int lbl_8062158C;
extern unsigned int lbl_80621590;
extern unsigned int lbl_80621594;
extern unsigned int lbl_80621598;
extern unsigned int lbl_8062159C;
extern unsigned int lbl_806215A0;
extern unsigned int lbl_806215A4;
extern unsigned int lbl_806215A8;
extern unsigned int lbl_806215AC;
extern unsigned int lbl_806215B0;
extern unsigned int lbl_806215B4;

// Samples both free-space measures and records a new low for either one.
extern "C" void SampleHeapFreeSpace(int memoryClass, unsigned int* freeBytes, unsigned int* largestBlock,
                                    unsigned int* minimumFree, unsigned int* minimumLargest)
{
    *freeBytes = MEM_totalunused(memoryClass);
    if (*freeBytes < *minimumFree) {
        *minimumFree = *freeBytes;
    }
    *largestBlock = MEM_largestunused(memoryClass);
    if (*largestBlock < *minimumLargest) {
        *minimumLargest = *largestBlock;
    }
}

// Samples the default, main and front-end heaps, avoiding a repeated main-heap sample.
extern "C" void UpdateHeapFreeSpaceSamples()
{
    if (lbl_8061B88C) {
        SampleHeapFreeSpace(0, &lbl_80621588, &lbl_8062158C, &lbl_80621590, &lbl_80621594);
        if (gMainHeap != lbl_8061A5A8) {
            SampleHeapFreeSpace(reinterpret_cast<int>(gMainHeap), &lbl_80621598, &lbl_8062159C,
                                &lbl_806215A0, &lbl_806215A4);
        }
        if (lbl_8061A5A8) {
            SampleHeapFreeSpace(reinterpret_cast<int>(lbl_8061A5A8), &lbl_806215A8, &lbl_806215AC,
                                &lbl_806215B0, &lbl_806215B4);
        }
    }
}

// Refreshes the heap diagnostics after a resource operation.
extern "C" void RefreshHeapFreeSpaceSamples()
{
    UpdateHeapFreeSpaceSamples();
}

// The default heap's last sampled total free space, in KiB.
extern "C" unsigned int GetDefaultHeapFreeKiB()
{
    return lbl_80621588 / 1024;
}

// The default heap's last sampled largest free block, in KiB.
extern "C" unsigned int GetDefaultHeapLargestFreeBlockKiB()
{
    return lbl_8062158C / 1024;
}

// The default heap's lowest tracked total free space, in KiB.
extern "C" unsigned int GetDefaultHeapMinimumFreeKiB()
{
    return lbl_80621590 / 1024;
}

// The default heap's lowest tracked largest free block, in KiB.
extern "C" unsigned int GetDefaultHeapMinimumLargestFreeBlockKiB()
{
    return lbl_80621594 / 1024;
}

// The main heap's lowest tracked total free space, in KiB.
extern "C" unsigned int GetMainHeapMinimumFreeKiB()
{
    return lbl_806215A0 / 1024;
}

// The main heap's lowest tracked largest free block, in KiB.
extern "C" unsigned int GetMainHeapMinimumLargestFreeBlockKiB()
{
    return lbl_806215A4 / 1024;
}

// The main heap's last sampled total free space, in KiB.
extern "C" unsigned int GetMainHeapFreeKiB()
{
    return lbl_80621598 / 1024;
}

// The main heap's last sampled largest free block, in KiB.
extern "C" unsigned int GetMainHeapLargestFreeBlockKiB()
{
    return lbl_8062159C / 1024;
}

// The front-end heap's lowest tracked total free space, in KiB.
extern "C" unsigned int GetFrontendHeapMinimumFreeKiB()
{
    return lbl_806215B0 / 1024;
}

// The front-end heap's lowest tracked largest free block, in KiB.
extern "C" unsigned int GetFrontendHeapMinimumLargestFreeBlockKiB()
{
    return lbl_806215B4 / 1024;
}

// The front-end heap's last sampled total free space, in KiB.
extern "C" unsigned int GetFrontendHeapFreeKiB()
{
    return lbl_806215A8 / 1024;
}

// The front-end heap's last sampled largest free block, in KiB.
extern "C" unsigned int GetFrontendHeapLargestFreeBlockKiB()
{
    return lbl_806215AC / 1024;
}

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
    float EvaluateDerivative(float t) const;
    float EvaluateSecondDerivative(float t) const;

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

// Returns the slope in local segment parameter units.
float CubicHermiteSegment::EvaluateDerivative(float t) const
{
    float result;
    float t2 = t * t;
    result = mLeftTangent
           - (t + t) * (3.0f * (mLeft - mRight) + (mLeftTangent + mLeftTangent) + mRightTangent)
           + t2 * (3.0f * ((mLeft - mRight) + (mLeft - mRight) + mLeftTangent + mRightTangent));
    return result;
}

// Returns the change in slope in local segment parameter units.
float CubicHermiteSegment::EvaluateSecondDerivative(float t) const
{
    float result;
    result = -2.0f * (3.0f * (mLeft - mRight) + (mLeftTangent + mLeftTangent) + mRightTangent)
           + t * (6.0f * ((mLeft - mRight) + (mLeft - mRight) + mLeftTangent + mRightTangent));
    return result;
}

class VectorHermiteCurve {
public:
    void Reset(float relativeTolerance);
    COORD3 EvaluatePosition(float t) const;
    COORD3 EvaluateDerivative(float t) const;
    COORD3 EvaluateSecondDerivative(float t) const;
    void AppendPoint(const COORD3& point, const COORD3& tangent);
    void AppendCurve(const VectorHermiteCurve& curve);
    int SelectSegment(float* parameter) const;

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
    int segment = SelectSegment(&parameter);
    COORD3 point;
    point.x = mX[segment].Evaluate(parameter);
    point.y = mY[segment].Evaluate(parameter);
    point.z = mZ[segment].Evaluate(parameter);
    return point;
}

// Evaluates the tangent vector at the requested curve parameter.
COORD3 VectorHermiteCurve::EvaluateDerivative(float t) const
{
    float parameter = t;
    int segment = SelectSegment(&parameter);
    COORD3 derivative;
    derivative.x = mX[segment].EvaluateDerivative(parameter);
    derivative.y = mY[segment].EvaluateDerivative(parameter);
    derivative.z = mZ[segment].EvaluateDerivative(parameter);
    return derivative;
}

// Evaluates how the tangent vector changes with the curve parameter.
COORD3 VectorHermiteCurve::EvaluateSecondDerivative(float t) const
{
    float parameter = t;
    int segment = SelectSegment(&parameter);
    COORD3 derivative;
    derivative.x = mX[segment].EvaluateSecondDerivative(parameter);
    derivative.y = mY[segment].EvaluateSecondDerivative(parameter);
    derivative.z = mZ[segment].EvaluateSecondDerivative(parameter);
    return derivative;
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

// Appends the other curve's first endpoint and each segment's right endpoint with their tangents.
void VectorHermiteCurve::AppendCurve(const VectorHermiteCurve& curve)
{
    int segmentCount = curve.mPointCount - 1;
    for (int i = 0; i < segmentCount; ++i) {
        COORD3 left;
        COORD3 right;
        COORD3 leftTangent;
        COORD3 rightTangent;
        curve.mX[i].Get(left.x, right.x, leftTangent.x, rightTangent.x);
        curve.mY[i].Get(left.y, right.y, leftTangent.y, rightTangent.y);
        curve.mZ[i].Get(left.z, right.z, leftTangent.z, rightTangent.z);
        if (i == 0) {
            AppendPoint(left, leftTangent);
        }
        AppendPoint(right, rightTangent);
    }
}

// Subtracts the selected segment index and bounds the remainder by the curve's point range.
int VectorHermiteCurve::SelectSegment(float* parameter) const
{
    int segment = (int)*parameter;
    int lastSegment = mPointCount - 2;
    segment = segment > lastSegment ? lastSegment : (segment < 0 ? 0 : segment);
    *parameter -= (float)segment;
    *parameter = *parameter > (float)(mPointCount - 1) ? (float)(mPointCount - 1)
               : (*parameter < 0.0f ? 0.0f : *parameter);
    return segment;
}
