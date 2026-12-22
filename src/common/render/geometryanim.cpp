// geometryanim.cpp: the models that go along a path through a ballpark. See stadiumanims.h. Built
// inside render_all.cpp; the file name is ours.
#include "common/render/stadiumanims.h"

#include "common/ai/scenes/scene.h"
#include "common/deleteandclear.h"
#include "common/render/actorrenderclient.h"
#include "common/delimitedtext.h"

#include <math.h>
#include <string.h>

// The name of the clients made here, "GeometryAnim".
extern const char* lbl_80620138;
// The words for eStadiumAnimEvent, in its order.
extern const char* lbl_8061FF8C[];

extern "C" void v3add(int count, const COORD3* left, const COORD3* right, COORD3* result);
extern "C" void v3scale(int count, const COORD3* source, float scale, COORD3* result);
extern "C" void v3unit(const COORD3* source, COORD3* result);

// Nothing is started yet.
cGeometryAnims::cGeometryAnims(cTPScene* scene) : cAnimClient(14, scene), mRecords(0), mNumRecords(0)
{
    SetName(lbl_80620138);
}

// The records belong to the asset manager.
cGeometryAnims::~cGeometryAnims()
{
}

// The place of a word in the list of events, or -1.
static int FindGeometryAnimEvent(const char* name)
{
    for (int i = 0; i <= saCUTOFF; ++i) {
        if (strcmp(name, lbl_8061FF8C[i]) == 0)
            return i;
    }
    return -1;
}

// The first line has the names of the columns and the second the number of records. Each record ends
// with the points of its path.
void cGeometryAnims::Load(const char* text, unsigned int length, cGeometryAnimRecord* records, int* count)
{
    unsigned int remaining = length;
    const char* cursor = text;
    const char* heading = 0;
    ReadDelimitedToken(&cursor, &heading, &remaining, '\n');
    ReadDelimitedIntInRange(&cursor, &remaining, count, 0, MAX_GEOMETRY_ANIMS, '\n');
    for (int i = 0; i < *count; ++i) {
        cGeometryAnimRecord* record = &records[i];
        const char* token;
        ReadDelimitedToken(&cursor, &token, &remaining, ',');
        strcpy(record->mName, token);
        ReadDelimitedToken(&cursor, &token, &remaining, ',');
        record->mEvent = FindGeometryAnimEvent(token);
        ReadDelimitedFloat(&cursor, &remaining, &record->mSpeed, ',');
        ReadDelimitedToken(&cursor, &token, &remaining, ',');
        switch (token[0]) {
        case 'l':
            record->mEnd = seLOOP;
            break;
        case 'p':
            record->mEnd = sePINGPONG;
            break;
        case 's':
            record->mEnd = seSTAY;
            break;
        case 'o':
        default:
            record->mEnd = seONCE;
            break;
        }
        ReadDelimitedIntInRange(&cursor, &remaining, &record->mNumPoints, 0,
                                cGeometryAnimRecord::MAX_POINTS, ',');
        for (int j = 0; j < record->mNumPoints; ++j) {
            ReadDelimitedFloat(&cursor, &remaining, &record->mPoints[j].x, ',');
            ReadDelimitedFloat(&cursor, &remaining, &record->mPoints[j].y, ',');
            if (j != record->mNumPoints - 1)
                ReadDelimitedFloat(&cursor, &remaining, &record->mPoints[j].z, ',');
            else
                ReadDelimitedFloat(&cursor, &remaining, &record->mPoints[j].z, '\n');
        }
    }
}

// An empty record that is not shown.
cGeometryAnimRecord::cGeometryAnimRecord()
{
    mEvent = saDISABLED;
    mSpeed = 0.0f;
    mEnd = seNONE;
    mNumPoints = 0;
    mActor = 0;
    mRestTime = 0.0f;
    for (int i = 0; i < MAX_POINTS; ++i) {
        mPoints[i].x = 0.0f;
        mPoints[i].y = 0.0f;
        mPoints[i].z = 0.0f;
    }
}

// Destroys the model's actor.
void cGeometryAnimRecord::Release()
{
    DELETE_AND_CLEAR(mActor);
}

// The record owns its actor.
cGeometryAnimRecord::~cGeometryAnimRecord()
{
    Release();
}

// Moves the models that were started, then the ones that always move. A model that is not started
// waits at the start of its path. One that stays when it is over is never marked as over.
void cGeometryAnims::ClientSlot5()
{
    float time = ((cTPScene*)mOwner)->GetFrameTime();
    int i;
    for (i = 0; i < MAX_STARTED_ANIMS; ++i) {
        cStartedGeometryAnim* shown = &mShown[i];
        cGeometryAnimRecord* record = mShown[i].mRecord;
        if (shown->mIsOver) {
            if (record && record->mEnd != seNONE)
                Show(record, 0.0f, 0);
        } else if (shown->IsOver(time)) {
            if (record && record->mEnd != seSTAY)
                mShown[i].mIsOver = 1;
            else
                Show(record, record->mRestTime, 1);
        } else {
            float elapsed = time - shown->mStartTime;
            Show(record, elapsed, 0);
        }
    }
    for (i = 0; i < mNumRecords; ++i) {
        cGeometryAnimRecord* record = &mRecords[i];
        if (record->mEvent == saALWAYS)
            Show(record, time, 0);
    }
}

// The angles that turn a model to face along a direction of length 1.
static inline void GetFacingAngles(const COORD3& direction, COORD3* angles)
{
    angles->x = asinf(-direction.y);
    if (direction.y >= 0.99999f)
        angles->y = 0.0f;
    else
        angles->y = atan2f(direction.x, direction.z);
    angles->z = 0.0f;
}

// Puts a model where it is at a time. It takes the same time for each leg of the path, and turns
// from the direction of one leg to that of the next while it goes along the first. atEnd is meant for
// the end of the path, but the number of the leg wraps round to the first, so the model stands on the
// second point. That is the end only when the path has two points.
void cGeometryAnims::Show(cGeometryAnimRecord* record, float time, int atEnd)
{
    float direction = record->GetDirection(time);
    int numLegs = record->mNumPoints - 1;
    float position = time * record->mSpeed * numLegs;
    int leg = ROUND((float)floor(position));
    float fraction = position - leg;
    if (atEnd) {
        leg = record->mNumPoints - 1;
        fraction = 1.0f;
    }
    int point;
    int step;
    const COORD3* from;
    const COORD3* to;
    if (direction == 1.0f) {
        point = leg % numLegs;
        from = &record->mPoints[point];
        to = &record->mPoints[point + 1];
        step = 2;
    } else {
        point = numLegs - leg % numLegs;
        // This is never so: leg % numLegs is less than numLegs.
        if (point == 0)
            point = 1;
        from = &record->mPoints[point];
        to = &record->mPoints[point - 1];
        step = -2;
    }
    COORD3 way;
    COORD3 heading;
    COORD3 facing;
    v3sub(1, to, from, &way);
    v3unit(&way, &heading);
    int next = point + step;
    if (next < record->mNumPoints && next >= 0) {
        COORD3 nextHeading;
        v3sub(1, &record->mPoints[next], to, &nextHeading);
        v3unit(&nextHeading, &nextHeading);
        v3scale(1, &heading, 1.0f - fraction, &heading);
        v3scale(1, &nextHeading, fraction, &nextHeading);
        v3add(1, &heading, &nextHeading, &facing);
        v3unit(&facing, &facing);
    } else {
        facing = heading;
    }
    if (direction == -1.0f)
        facing = Negate(facing);
    COORD3 angles;
    GetFacingAngles(facing, &angles);
    COORD3 place;
    v3scale(1, &way, fraction, &place);
    v3add(1, &place, from, &place);
    record->mActor->SetPosition(place);
    record->mActor->SetAngles(angles);
}

// The actors draw themselves.
void cGeometryAnims::Update()
{
}

// Saves the number of animations that are going on, and each of them.
int cGeometryAnims::SavePose(unsigned int** stream)
{
    int count = 0;
    for (int i = 0; i < MAX_STARTED_ANIMS; ++i) {
        if (mStarted[i].mRecord && mStarted[i].mRecord->mEnd != seNONE)
            ++count;
    }
    unsigned int* out = *stream;
    cStadiumAnimsHeader header;
    header.mCount = count;
    *(cStadiumAnimsHeader*)out = header;
    out++;
    cStartedGeometryAnim** started = (cStartedGeometryAnim**)&out;
    for (int i = 0; i < MAX_STARTED_ANIMS; ++i) {
        if (mStarted[i].mRecord && mStarted[i].mRecord->mEnd != seNONE) {
            *(*started)++ = mStarted[i];
        }
    }
    *stream = out;
    return 1;
}

// The track has nothing to show.
void cGeometryAnims::ClearTrack(int track)
{
    cPoseTrack* state = &mTracks[track];
    state->mFrom = 0;
    state->mTo = 0;
    state->mWeight = 0.0f;
}

// Keeps the two samples the track is between.
void cGeometryAnims::SetTrack(int track, const unsigned int* from, const unsigned int* to, float weight)
{
    cPoseTrack* state = &mTracks[track];
    state->mFrom = from;
    state->mTo = to;
    state->mWeight = weight;
}

// The track shows what track 1 does.
void cGeometryAnims::CopyTrack(int track)
{
    cPoseTrack* state = &mTracks[track];
    *state = mTracks[1];
}

// Takes the animations to show from the later of the track's samples.
void cGeometryAnims::ApplyTrack(int track)
{
    cPoseTrack* state = &mTracks[track];
    const cStadiumAnimsHeader* in = (const cStadiumAnimsHeader*)state->mTo;
    for (int i = 0; i < MAX_STARTED_ANIMS; ++i) {
        mShown[i].mRecord = 0;
        mShown[i].mStartTime = 0.0f;
        mShown[i].mIsOver = 1;
    }
    if (in) {
        const cStartedGeometryAnim* started = (const cStartedGeometryAnim*)(in + 1);
        for (int i = 0; i < in->mCount; ++i)
            mShown[i] = started[i];
    }
}

// An animation that goes once, or once and then stays, has an end, when it has gone along the path.
bool cStartedGeometryAnim::IsOver(float time)
{
    if (!mIsOver) {
        switch (mRecord->mEnd) {
        case seNONE:
            return true;
        case seLOOP:
        case sePINGPONG:
            return false;
        case seONCE:
        case seSTAY: {
            float elapsed = time - mStartTime;
            return elapsed * mRecord->mSpeed > 1.0f;
        }
        }
    }
    return true;
}

// An animation that goes back turns round each time it has gone along the path.
float cGeometryAnimRecord::GetDirection(float time)
{
    switch (mEnd) {
    case seLOOP:
    case seONCE:
    case seSTAY:
        return 1.0f;
    case sePINGPONG: {
        float rounds = time * mSpeed;
        int round = ROUND((float)floor(rounds));
        float direction = (round & 1) == 0 ? 1.0f : -1.0f;
        return direction;
    }
    }
    return 0.0f;
}

// The first record with this event, or 0.
cGeometryAnimRecord* cGeometryAnims::Find(int event)
{
    for (int i = 0; i < mNumRecords; ++i) {
        cGeometryAnimRecord* record = &mRecords[i];
        if (record->mEvent == event)
            return record;
    }
    return 0;
}

// The record with this name, or 0. Capitals do not matter.
cGeometryAnimRecord* cGeometryAnims::Find(const char* name)
{
    for (int i = 0; i < mNumRecords; ++i) {
        if (strcasecmp(mRecords[i].mName, name) == 0)
            return &mRecords[i];
    }
    return 0;
}

// Looks at the first animation with this event that is shown.
bool cGeometryAnims::IsPlaying(int event, float time, int* found)
{
    *found = 0;
    for (int i = 0; i < MAX_STARTED_ANIMS; ++i) {
        if (mShown[i].mRecord && mShown[i].mRecord->mEvent == event) {
            *found = 1;
            return !mShown[i].IsOver(time);
        }
    }
    return false;
}

// Starts every animation with this event. One that was started before starts again, and a new one takes
// the first place that was never used: an animation keeps its place when it is over. When all the places
// are taken slot stays -1, and this writes in front of the list.
void cGeometryAnims::Start(int event)
{
    for (int i = 0; i < mNumRecords; ++i) {
        cGeometryAnimRecord* record = &mRecords[i];
        if (record->mEvent == event) {
            int slot = -1;
            for (int j = 0; j < MAX_STARTED_ANIMS; ++j) {
                if (mStarted[j].mRecord == record) {
                    slot = j;
                    break;
                }
            }
            if (slot == -1) {
                for (int j = 0; j < MAX_STARTED_ANIMS; ++j) {
                    if (mStarted[j].mRecord == 0) {
                        slot = j;
                        break;
                    }
                }
            }
            mStarted[slot].mIsOver = 0;
            mStarted[slot].mStartTime = ((cTPScene*)mOwner)->GetFrameTime();
            mStarted[slot].mRecord = record;
        }
    }
}

// Ends every animation with this event.
void cGeometryAnims::Stop(int event)
{
    for (int i = 0; i < MAX_STARTED_ANIMS; ++i) {
        if (!mStarted[i].mIsOver && mStarted[i].mRecord->mEvent == event)
            mStarted[i].mIsOver = 1;
    }
}

// Makes the actor that shows a record, if it has none, and puts it at the start of its path, facing
// the second point.
void cGeometryAnims::CreateActor(int index, EAGL::Model* model)
{
    cGeometryAnimRecord* record = &mRecords[index];
    void* scene = mOwner;
    if (!record->mActor) {
        cAnimActor* actor = new ((cMemHeap*)0) cAnimActor(14, scene);
        actor->SetName(record->mName);
        new ((cMemHeap*)0) cActorRenderClient(32, actor, scene, model, 0);
        mRecords[index].mActor = actor;
    }
    mRecords[index].mActor->SetPosition(mRecords[index].mPoints[0]);
    if (mRecords[index].mNumPoints > 1) {
        COORD3 way;
        COORD3 facing;
        COORD3 angles;
        v3sub(1, &mRecords[index].mPoints[1], &mRecords[index].mPoints[0], &way);
        v3unit(&way, &facing);
        GetFacingAngles(facing, &angles);
        mRecords[index].mActor->SetAngles(angles);
    }
}
