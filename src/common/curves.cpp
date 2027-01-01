// curves.cpp: curves through given points: the ones in the tuning data, and the ones that players run
// along. Included by debug_all.cpp. The file name is ours.
#include "common/clamp.h"
#include "common/hermitecurve.h"
#include "common/spline.h"
#include "gamelib/corelib/texttoken.h"
#include "gamelib/gamelib.h"
#include "realcore/realmath.h"

#include <stdlib.h>

// One of the six parts of the object below. Only the object's own start and end use it.
class cUnusedCurvePart {
public:
    cUnusedCurvePart();
    virtual ~cUnusedCurvePart();
    void Release();

private:
    int mUnk0;
    int mUnk4;
    int mUnk8;
};

// The class of a global object that the game starts and ends (0x80691C3C) and does not use.
class cUnusedCurveSet {
public:
    cUnusedCurveSet();
    virtual ~cUnusedCurveSet();

private:
    cUnusedCurvePart mParts[6]; // 0x00
    int mUnk60;            // 0x60 nothing sets it
};

// Nothing uses it.
cUnusedCurveSet gUnusedCurveSet;

// Starts empty.
cUnusedCurvePart::cUnusedCurvePart() : mUnk0(0), mUnk4(0), mUnk8(0)
{
}

// Lets go of what it holds.
cUnusedCurvePart::~cUnusedCurvePart()
{
    Release();
    mUnk8 = 0;
}

// Nothing is left of what it did.
void cUnusedCurvePart::Release()
{
}

// Its parts start empty.
cUnusedCurveSet::cUnusedCurveSet()
{
}

// Its parts let go of what they hold.
cUnusedCurveSet::~cUnusedCurveSet()
{
}

// Reads the three numbers, of which the last member comes first in the text.
void cParsedNumbers::Parse(const char* text, int size)
{
    char token[25];
    int length = 0;
    const char* cursor = text;
    CopyToken(cursor, size, token, sizeof(token), ',', &length);
    mUnkC = atof(token);
    cursor += length + 1;
    CopyToken(cursor, size, token, sizeof(token), ',', &length);
    mUnk4 = atof(token);
    cursor += length + 1;
    CopyToken(cursor, size, token, sizeof(token), '#', &length);
    mUnk8 = atof(token);
}

// Starts with no control points until a curve is loaded.
cSpline::cSpline() : mPoints(0), mCount(0)
{
}

// Releases the curve's control points before the owner is destroyed.
cSpline::~cSpline()
{
    Clear();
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

// The curve's height at a point along it. Outside the points it stays at the height of the nearest
// one.
float cSpline::Evaluate(float argument)
{
    float result = 0.0f;
    if (mCount > 1) {
        int found = 0;
        int i = -1;
        if (mPoints[0].mArgument > argument)
            return mPoints[0].mValue;
        if (mPoints[mCount - 1].mArgument <= argument)
            return mPoints[mCount - 1].mValue;
        do {
            ++i;
            if (i < mCount) {
                if (mPoints[i].mArgument > argument) {
                    found = 1;
                    --i;
                } else if (mPoints[i].mArgument == argument) {
                    found = 1;
                }
            }
        } while (!found);
        if (i != -1 && i != mCount) {
            float t = (argument - mPoints[i].mArgument) / (mPoints[i + 1].mArgument - mPoints[i].mArgument);
            float value = EvaluateSegment(i, t);
            result = value;
        }
    }
    return result;
}

// Reads a count followed by argument, value and tangent triples. A zero count preserves the curve.
void cSpline::Parse(const char* text, int size)
{
    char token[25];
    int length = 0;
    CopyToken(text, size, token, sizeof(token), '#', &length);
    int count = atoi(token);
    text += length + 1;
    if (count) {
        mCount = count;
        if (mPoints) {
            delete[] mPoints;
            mPoints = 0;
        }
        if (mCount) {
            mPoints = new ((cMemHeap*)((unsigned int)cMemHeap::sMain | 0x100)) cSplinePoint[mCount];
            for (int i = 0; i < mCount; ++i) {
                CopyToken(text, size, token, sizeof(token), ',', &length);
                float argument = atof(token);
                text += length + 1;
                CopyToken(text, size, token, sizeof(token), ',', &length);
                float value = atof(token);
                text += length + 1;
                CopyToken(text, size, token, sizeof(token), '#', &length);
                float tangent = atof(token);
                text += length + 1;
                mPoints[i].mArgument = argument;
                mPoints[i].mValue = value;
                mPoints[i].mTangent = tangent;
            }
        }
    }
}

// The height a fraction of the way from one point to the next. The slopes are given for a tenth of
// the way.
float cSpline::EvaluateSegment(int point, float t)
{
    float t2 = t * t;
    float t3 = t2 * t;
    float left = mPoints[point].mValue;
    float right = mPoints[point + 1].mValue;
    float leftTangent = mPoints[point].mTangent * 10.0f;
    float rightTangent = mPoints[point + 1].mTangent * 10.0f;
    return (2.0f * t3 - 3.0f * t2 + 1.0f) * left +
           (-2.0f * t3 + 3.0f * t2) * right +
           (t3 - 2.0f * t2 + t) * leftTangent +
           (t3 - t2) * rightTangent;
}

// Interpolates between two scalar endpoints using their tangent values.
float InterpolateCubicHermite(float left, float right, float leftTangent, float rightTangent, float t)
{
    float t2 = t * t;
    float t3 = t2 * t;
    return (2.0f * t3 - 3.0f * t2 + 1.0f) * left +
           (-2.0f * t3 + 3.0f * t2) * right +
           (t3 - 2.0f * t2 + t) * leftTangent +
           (t3 - t2) * rightTangent;
}

// Would find another copy of a file. There is none to find on this console.
extern "C" int FindOtherFile(char* path, const char* name, int size)
{
    return 0;
}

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
           - t2 * (3.0f * (mLeft - mRight) + 2.0f * mLeftTangent + mRightTangent)
           + t3 * (2.0f * (mLeft - mRight) + mLeftTangent + mRightTangent);
    return result;
}

// Returns the slope in local segment parameter units.
float CubicHermiteSegment::EvaluateDerivative(float t) const
{
    float result;
    float t2 = t * t;
    result = mLeftTangent
           - 2.0f * t * (3.0f * (mLeft - mRight) + 2.0f * mLeftTangent + mRightTangent)
           + 3.0f * t2 * (2.0f * (mLeft - mRight) + mLeftTangent + mRightTangent);
    return result;
}

// Returns the change in slope in local segment parameter units.
float CubicHermiteSegment::EvaluateSecondDerivative(float t) const
{
    float result;
    result = -2.0f * (3.0f * (mLeft - mRight) + 2.0f * mLeftTangent + mRightTangent)
           + 6.0f * t * (2.0f * (mLeft - mRight) + mLeftTangent + mRightTangent);
    return result;
}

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
    int segment = CLAMP((int)*parameter, 0, mPointCount - 2);
    *parameter -= (float)segment;
    *parameter = CLAMP(*parameter, 0.0f, mPointCount - 1);
    return segment;
}

// Goes a distance in a straight line from a point on the curve to a later one, and returns where that
// is along the curve. The step it takes is changed until the distance is close enough.
float VectorHermiteCurve::Advance(int* found, const float start, const float distance)
{
    if (start < 0.0f) {
        *found = 0;
        return 0.0f;
    }
    float last = mPointCount - 1;
    if (start > last) {
        *found = 0;
        return last;
    }
    if (distance == 0.0f) {
        *found = 1;
        return start;
    }
    COORD3 to;
    COORD3 from = EvaluatePosition(start);
    float squared;
    float step;
    float t;
    int isAtEnd = 0;
    float wanted = distance * distance;
    float most = wanted * mMaxDistanceRatioSquared;
    float least = wanted * mMinDistanceRatioSquared;
    if (mPreviousSearchStep <= 0.0f || mPreviousSearchStep >= 1.0f)
        step = 0.05f;
    else
        step = mPreviousSearchStep;
    from = EvaluatePosition(start);
    int tries = 1;
    t = start + step;
    for (;;) {
        if (t > last) {
            t = last;
            if (isAtEnd) {
                *found = 0;
                break;
            }
            isAtEnd = 1;
        } else {
            isAtEnd = 0;
        }
        to = EvaluatePosition(t);
        squared = LengthSquared(Subtract(from, to));
        if ((squared >= least && squared <= most) || tries > 10) {
            *found = 1;
            break;
        }
        ++tries;
        step *= Sqrt(wanted / squared);
        t = start + step;
    }
    mPreviousSearchStep = step;
    return t;
}

// Where along the curve a distance from a point on it is, measured on the curve in steps of a
// hundredth of a segment. Returns 1 when the curve ends before.
float VectorHermiteCurve::FindDistance(float start, float distance)
{
    COORD3 to;
    COORD3 from;
    float travelled = 0.0f;
    float t = start;
    float last = mPointCount - 1;
    from = EvaluatePosition(t);
    for (;;) {
        t += 0.01f;
        if (t >= last)
            return 1.0f;
        to = EvaluatePosition(t);
        float length = Length(Subtract(to, from));
        if (travelled + length >= distance) {
            float excess = (travelled + length - distance) / length;
            t -= excess * 0.01f;
            return t;
        }
        travelled += length;
        from = to;
    }
}

// The length of the curve from a point on it to its end.
float VectorHermiteCurve::GetLength(int, float start)
{
    COORD3 to;
    COORD3 from;
    float travelled = 0.0f;
    float t = start;
    float last = mPointCount - 1;
    from = EvaluatePosition(t);
    float step = (last - start) * 0.01f;
    step = CLAMP(step, 0.001f, 0.01f);
    for (;;) {
        t += step;
        if (t >= last) {
            to = EvaluatePosition(mPointCount - 1);
            travelled += Length(Subtract(to, from));
            return travelled;
        }
        to = EvaluatePosition(t);
        travelled += Length(Subtract(to, from));
        from = to;
    }
}

// Where along the curve is closest to a point, looking a little way on from start and, when that is
// no closer, a little way back.
float VectorHermiteCurve::FindClosest(const COORD3& point, float start, float)
{
    float distance;
    float least;
    float t;
    float closest = start;
    const float kReach = 0.05f;
    const float kStep = 0.00001f;
    int isAhead = 0;
    COORD3 position = EvaluatePosition(start);
    least = Length(Subtract(position, point));
    t = start + kStep;
    while (t < start + kReach && (t <= mPointCount - 1) == true) {
        position = EvaluatePosition(t);
        distance = Length(Subtract(position, point));
        if (distance >= least)
            break;
        isAhead = 1;
        least = distance;
        closest = t;
        t += kStep;
    }
    if (!isAhead) {
        t = start - kStep;
        while (t > start - kReach && t >= 0.0f) {
            position = EvaluatePosition(t);
            distance = Length(Subtract(position, point));
            if (distance >= least)
                break;
            least = distance;
            closest = t;
            t -= kStep;
        }
    }
    return closest;
}

// How sharply the curve bends at a point on it. With isSigned, a bend to one side is negative.
float VectorHermiteCurve::GetCurvature(int isSigned, float t)
{
    COORD3 slope = EvaluateDerivative(t);
    COORD3 bend = EvaluateSecondDerivative(t);
    float speedSquared = DotProduct(slope, slope);
    float change = Length(bend);
    float curvature = change / speedSquared;
    if (isSigned) {
        curvature *= Sign(CrossProduct(slope, bend).y);
    }
    return curvature;
}

// Whether the lines that help the programmers are drawn. Not in the shipping game.
static inline bool AreDebugLinesDrawn()
{
    return false;
}

static inline void DrawDebugLine(cTPScene*, const COORD3&, const COORD3&, const cFloatColor&)
{
}

// Draws the curve for the programmers from a point on it to its end, with a post 6 inches high at
// each step.
void VectorHermiteCurve::Draw(cTPScene* scene, const cFloatColor& colour, float start, float size)
{
    if (AreDebugLinesDrawn()) {
        const COORD3 post = {0.0f, 6.0f, 0.0f};
        float last = mPointCount - 1;
        COORD3 from = EvaluatePosition(start);
        for (float t = start; t < last; t += 0.01f) {
            COORD3 to = EvaluatePosition(t);
            DrawDebugLine(scene, from, to, colour);
            DrawDebugLine(scene, to, Add(to, post), colour);
            from = to;
        }
    }
}
