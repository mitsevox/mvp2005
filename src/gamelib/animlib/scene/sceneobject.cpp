// An object placed in the world: its matrix, and how its place and turn are saved and blended.
const char* gUnusedTransformText = "Transform"; // nothing reads it

// The angles are kept in radians, but the matrix is made from degrees.
void cSceneObject::BuildTransform()
{
    float degrees = 57.295776f;
    const COORD3& position = GetPosition();
    if (mUseQuat) {
        mTransform.BuildSQT(mScale.x, mScale.y, mScale.z, mQuat.x, mQuat.y, mQuat.z, mQuat.w,
                            position.x, position.y, position.z);
    } else {
        const COORD3& angles = mAngles;
        mTransform.BuildSRT(mScale.x, mScale.y, mScale.z, angles.x * degrees, angles.y * degrees,
                            angles.z * degrees, position.x, position.y, position.z);
    }
}

// Transforms all four components through the staged point operation.
void cSceneObject::TransformLocalPoint(const COORD4* input, COORD4* output)
{
    if (!mMatrixValid)
        BuildTransform();
    COORD4 point = *input;
    COORD4 result = *output;
    mTransform.TransformPoint(point, result);
    *output = result;
}

// Applies the placement matrix's three-component point operation.
void cSceneObject::TransformLocalPoint(const COORD3* input, COORD3* output)
{
    if (!mMatrixValid)
        BuildTransform();
    mTransform.TransformPoint(*input, *output);
}

// Records a complete translation in the pose stream.
void cSceneObject::SavePosition(unsigned int** stream)
{
    COORD3* position = (COORD3*)*stream;
    *position++ = mPosition;
    *stream = (unsigned int*)position;
}

// Places the object between two recorded positions.
void cSceneObject::BlendPosition(const unsigned int** from, const unsigned int** to, float t)
{
    float fraction = t;
    if (*from && *to) {
        COORD3 start = *(*(const COORD3**)from)++;
        COORD3 end = *(*(const COORD3**)to)++;
        SetPosition(Add(Scale(Subtract(end, start), fraction), start));
    }
}

// Records the active rotation representation without converting it.
void cSceneObject::SaveRotation(unsigned int** stream)
{
    if (mUseQuat) {
        const cQuat& quat = mQuat;
        *(float*)(*stream)++ = quat.x;
        *(float*)(*stream)++ = quat.y;
        *(float*)(*stream)++ = quat.z;
        *(float*)(*stream)++ = quat.w;
    } else {
        COORD3* angles = (COORD3*)*stream;
        *angles++ = mAngles;
        *stream = (unsigned int*)angles;
    }
}

// Turns the object to between two recorded rotations. Two quaternions are mixed as quaternions and
// two sets of angles an angle at a time; when only one is a quaternion, the object takes it as it
// is.
void cSceneObject::BlendRotation(const unsigned int** from, const unsigned int** to, const float t,
                                 int fromQuat, int toQuat)
{
    COORD3 fromAngles;
    COORD3 toAngles;
    if (*from && *to) {
        if (fromQuat && toQuat) {
            cQuat start((*(const float**)from)[0], (*(const float**)from)[1],
                        (*(const float**)from)[2], (*(const float**)from)[3]);
            *from += 4;
            cQuat end((*(const float**)to)[0], (*(const float**)to)[1],
                      (*(const float**)to)[2], (*(const float**)to)[3]);
            *to += 4;
            cQuat result;
            BlendTurns(*(COORD4*)&start, *(COORD4*)&end, t, (COORD4*)&result);
            SetQuat(result);
        } else if (fromQuat || toQuat) {
            if (toQuat) {
                fromAngles = *(*(const COORD3**)from)++;
                cQuat end((*(const float**)to)[0], (*(const float**)to)[1],
                          (*(const float**)to)[2], (*(const float**)to)[3]);
                *to += 4;
                SetQuat(end);
            } else {
                toAngles = *(*(const COORD3**)to)++;
                cQuat start((*(const float**)from)[0], (*(const float**)from)[1],
                            (*(const float**)from)[2], (*(const float**)from)[3]);
                *from += 4;
                SetQuat(start);
            }
        } else {
            fromAngles = *(*(const COORD3**)from)++;
            toAngles = *(*(const COORD3**)to)++;
            COORD3 result = gZeroCoord3;
            result.x = fromAngles.x + AngleBetween(toAngles.x, fromAngles.x) * t;
            result.y = fromAngles.y + AngleBetween(toAngles.y, fromAngles.y) * t;
            result.z = fromAngles.z + AngleBetween(toAngles.z, fromAngles.z) * t;
            SetAngles(result);
        }
    }
}
