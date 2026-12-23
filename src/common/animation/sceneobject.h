// sceneobject.h: the placed object at the root of every animated actor and player: a position, a
// rotation and a scale. Its out-of-line code (0x8037D92C..0x8037E050) is unsplit and which library
// it belongs to is not known, so the header sits with its main user, the animation code; its inline
// members were emitted as weak copies (the pool after the game code, 0x8035A618..0x8035A6F4).
// Names are ours (evidence.tsv). In progress: 0x04..0x1F are not read by any
// matched code yet.
#ifndef SCENEOBJECT_H
#define SCENEOBJECT_H

#include "eagl/transform.h"
#include "realcore/realmath.h"


// A rotation as a quaternion (x, y, z, w). The default constructor (0x80379324) sets all four to 0.
class cQuat : public COORD4 {
public:
    cQuat();
    cQuat(const COORD4& q);
    cQuat(float xValue, float yValue, float zValue, float wValue);
    // The scalar and the vector part.
    cQuat(float scalar, const COORD3& vector);
    cQuat(const cQuat& q);
};

// The turn by angle around an axis.
cQuat QuatFromAxisAngle(const COORD3& axis, float angle);
// The shortest turn from one direction to another (bat.cpp).
cQuat QuatBetween(const COORD3& from, const COORD3& to);

// The identity rotation (0, 0, 0, 1), filled in at startup.
extern cQuat gIdentityQuat;
// The zero quaternion (all four 0), filled in at startup.
extern cQuat gZeroQuat;

// Adds a word to the stream a pose is saved to, and moves the stream past it.
inline void SaveWord(unsigned int** stream, unsigned int value) {
    *(*stream)++ = value;
}

// An object placed in the world. Code saves and blends its placement through word streams, the
// recorded poses an animated actor plays back (animactor.h).
class cSceneObject {
public:
    cSceneObject() { Reset(); }
    virtual ~cSceneObject() {}

    // Places the object at (x, y, z); its matrix is rebuilt on next use.
    virtual void SetPosition(float x, float y, float z) {
        mMatrixValid = 0;
        mPosition.x = x;
        mPosition.y = y;
        mPosition.z = z;
    }
    virtual void SetPosition(const COORD3& position) {
        mMatrixValid = 0;
        mPosition = position;
    }
    const COORD3& GetPosition() const { return mPosition; }
    // The spot on the ground below the object.
    COORD3 GetGroundPosition() const {
        COORD3 position = mPosition;
        position.y = 0.0f;
        return position;
    }

    // Turns the object by three angles, in radians.
    void SetAngles(float x, float y, float z) {
        mMatrixValid = 0;
        mUseQuat = 0;
        mAngles.x = x;
        mAngles.y = y;
        mAngles.z = z;
    }

    void SetAngles(const COORD3& angles) {
        mMatrixValid = 0;
        mUseQuat = 0;
        mAngles = angles;
    }

    const COORD3& GetAngles() const { return mAngles; }

    // Turns the object about the vertical axis alone, in radians.
    void SetHeadingAngle(float angle) {
        mMatrixValid = 0;
        mUseQuat = 0;
        mAngles.y = angle;
    }

    // Turns the object to a rotation, which it then holds as a quaternion.
    void SetQuat(const cQuat& quat) {
        mMatrixValid = 0;
        mUseQuat = 1;
        mQuat = quat;
    }

    void SetScale(const COORD3& scale) {
        mMatrixValid = 0;
        mScale = scale;
    }
    void SetScale(float x, float y, float z) {
        mMatrixValid = 0;
        mScale.x = x;
        mScale.y = y;
        mScale.z = z;
    }

    // Builds the transform when its position, rotation or scale has changed.
    const EAGL::Transform* GetCachedTransform() {
        if (!mMatrixValid)
            BuildTransform();
        mMatrixValid = 1;
        return &mTransform;
    }

    // Makes the matrix from the position, the rotation and the scale.
    void BuildTransform();

    // Transforms a local point using the object's placement matrix.
    void TransformLocalPoint(const COORD3* input, COORD3* output);
    void TransformLocalPoint(const COORD4* input, COORD4* output);

    // Back to the origin, unrotated, at scale 1.
    void Reset() {
        mMatrixValid = 0;
        mUseQuat = 0;
        mScale.x = mScale.y = mScale.z = 1.0f;
        mAngles.x = mAngles.y = mAngles.z = 0.0f;
        mQuat = gZeroQuat;
        mPosition.x = mPosition.y = mPosition.z = 0.0f;
    }

    // Writes the position (3 words) at *stream and moves *stream past it.
    void SavePosition(unsigned int** stream);
    // Writes the rotation at *stream and moves past it: the quaternion (4 words) when mUseQuat is
    // set, else the three angles (3 words).
    void SaveRotation(unsigned int** stream);
    // Sets the position between the ones saved at *from and *to (t 0 to 1) and moves both past them.
    void BlendPosition(const unsigned int** from, const unsigned int** to, float t);
    // The same for the rotation; fromQuat and toQuat say which form each stream saved.
    void BlendRotation(const unsigned int** from, const unsigned int** to, float t, int fromQuat,
                       int toQuat);

    int mMatrixValid;        // 0x00 0 when the placement changed since the matrix was built
    char mPad04[0x1C];       // 0x04 unknown: not read by matched code
    EAGL::Transform mTransform; // 0x20 cached transform matrix
    COORD3 mPosition;        // 0x60
    int mUseQuat;            // 0x6C nonzero: mQuat holds the rotation, else mAngles
    COORD3 mAngles;          // 0x70
    cQuat mQuat;             // 0x7C
    COORD3 mScale;           // 0x8C
};

#endif
