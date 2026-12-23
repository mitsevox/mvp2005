// textureanim.cpp: the textures of a ballpark that move, such as the sky and the advertising boards.
// See stadiumanims.h. Built inside render_all.cpp; the file name is ours.
#include "common/render/stadiumanims.h"

#include "common/ai/general/stadium.h"
#include "common/ai/scenes/scene.h"
#include "common/assetmanager/assetmanager_io.h"
#include "common/delimitedtext.h"

#include <math.h>
#include <string.h>

// The smaller of two values.
#define MIN(a, b) ((a) > (b) ? (b) : (a))

// The name of the clients made here, "TextureAnim".
extern const char* lbl_8061FF88;
// The words for eStadiumAnimEvent, in its order.
extern const char* lbl_8061FF8C[];
// Moves the textures of the boards that show the batting minigame's ramps.
extern "C" void fn_802BA96C(ResourcePoller* poller, int event, cTextureAnimRecord* record, float time,
                            cTextureAnims* anims);
extern ResourcePoller* lbl_8061EAE4;

// From inches a second, the unit of the wind, to miles an hour.
static const float kMph = 17.6f;
// The wind in miles an hour over this is how many times a second the sky goes round. What the number
// measures is not known.
static const float kSkyWindScale = 4600.0f;

// Nothing is started yet.
cTextureAnims::cTextureAnims(cTPScene* scene) : cAnimClient(13, scene), mRecords(0), mNumRecords(0)
{
    SetName(lbl_8061FF88);
}

// The records belong to the asset manager.
cTextureAnims::~cTextureAnims()
{
}

// The place of a word in the list of events, or -1.
static int FindStadiumAnimEvent(const char* name)
{
    for (int i = 0; i <= saCUTOFF; ++i) {
        if (strcmp(name, lbl_8061FF8C[i]) == 0)
            return i;
    }
    return -1;
}

// The first line has the names of the columns and the second the number of records.
void cTextureAnims::Load(const char* text, unsigned int length, cTextureAnimRecord* records, int* count)
{
    unsigned int remaining = length;
    const char* cursor = text;
    const char* heading = 0;
    for (int i = 0; i < 7; ++i)
        ReadDelimitedToken(&cursor, &heading, &remaining, ',');
    ReadDelimitedToken(&cursor, &heading, &remaining, '\n');
    ReadDelimitedIntInRange(&cursor, &remaining, count, 0, MAX_TEXTURE_ANIMS, '\n');
    for (int i = 0; i < *count; ++i) {
        cTextureAnimRecord* record = &records[i];
        const char* token;
        int slides;
        ReadDelimitedToken(&cursor, &token, &remaining, ',');
        strcpy(record->mName, token);
        ReadDelimitedIntInRange(&cursor, &remaining, &slides, 0, 1, ',');
        record->mSlides = slides;
        ReadDelimitedToken(&cursor, &token, &remaining, ',');
        record->mEvent = FindStadiumAnimEvent(token);
        ReadDelimitedIntInRange(&cursor, &remaining, &record->mColumns, 0, 1000000, ',');
        if (record->mColumns == 0)
            record->mColumns = 1;
        ReadDelimitedIntInRange(&cursor, &remaining, &record->mRows, 0, 1000000, ',');
        if (record->mRows == 0)
            record->mRows = 1;
        ReadDelimitedFloat(&cursor, &remaining, &record->mSpeedU, ',');
        ReadDelimitedFloat(&cursor, &remaining, &record->mSpeedV, ',');
        ReadDelimitedToken(&cursor, &token, &remaining, '\n');
        switch (token[0]) {
        case 'l':
            record->mEnd = seLOOP;
            break;
        case 'p':
            record->mEnd = sePINGPONG;
            break;
        case 'o':
        default:
            record->mEnd = seONCE;
            break;
        }
    }
}

// Shows one picture of the sheet.
void cTextureAnimRecord::SetFrame(int column, int row)
{
    SetOffset((float)column / mColumns, (float)row / mRows);
}

// An empty record.
cTextureAnimRecord::cTextureAnimRecord()
{
    mColumns = 0;
    mRows = 0;
    mEnd = seNONE;
    mOffset = 0;
    strcpy(mName, "");
}

// Nothing to do before the scene is drawn.
void cTextureAnims::ClientSlot5()
{
}

// Moves a texture to where it is at a time. With a speed of its own it slides that way; else it goes
// as its record says.
void cTextureAnims::Show(cTextureAnimRecord* record, float time, const COORD3* speed)
{
    if (record->mSlides) {
        if (!speed) {
            float u = time * record->mSpeedU;
            float v = time * record->mSpeedV;
            float offsetU = u - (float)floor(u);
            float offsetV = v - (float)floor(v);
            float direction = record->GetDirection(time);
            if (direction == 1.0f)
                record->SetOffset(offsetU, offsetV);
            else
                record->SetOffset(1.0f - offsetU, 1.0f - offsetV);
        } else {
            float u = time * speed->x;
            float v = time * speed->z;
            float offsetU = u - (float)floor(u);
            float offsetV = v - (float)floor(v);
            record->SetOffset(offsetU, offsetV);
        }
    } else {
        int column = (int)(time * record->mSpeedU * record->mColumns);
        int row = (int)(time * record->mSpeedV * record->mRows);
        record->SetFrame(column % record->mColumns, row % record->mRows);
    }
}

// Moves the textures that were started, then the ones that always move. The boards of the ramps are
// moved by the ramps' own clock, and the sky that goes four ways goes with the wind.
void cTextureAnims::Update()
{
    float time = ((cTPScene*)mOwner)->GetTime();
    int i;
    for (i = 0; i < MAX_STARTED_ANIMS; ++i) {
        cStartedTextureAnim* shown = &mShown[i];
        if (!shown->mIsOver) {
            cTextureAnimRecord* record = mShown[i].mRecord;
            float elapsed = time - shown->mStartTime;
            if (shown->IsOver(time))
                mShown[i].mIsOver = 1;
            else
                Show(record, elapsed, 0);
        }
    }
    for (i = 0; i < mNumRecords; ++i) {
        cTextureAnimRecord* record = &mRecords[i];
        switch (record->mEvent) {
        case saALWAYS:
        case saSKY:
            if (gAnimateTextures)
                Show(record, time, 0);
            break;
        case saRAMPLEFT:
            if (gAnimateTextures && lbl_8061EAE4)
                fn_802BA96C(lbl_8061EAE4, saRAMPLEFT, record, time, this);
            break;
        case saRAMPCENTER:
            if (gAnimateTextures && lbl_8061EAE4)
                fn_802BA96C(lbl_8061EAE4, saRAMPCENTER, record, time, this);
            break;
        case saRAMPRIGHT:
            if (gAnimateTextures && lbl_8061EAE4)
                fn_802BA96C(lbl_8061EAE4, saRAMPRIGHT, record, time, this);
            break;
        case saSKY4WAY:
            if (gAnimateTextures) {
                COORD3 speed;
                speed = ((cTPScene*)mOwner)->mStadium->GetWind();
                speed.x /= -(kMph * kSkyWindScale);
                speed.z /= -(kMph * kSkyWindScale);
                Show(record, time, &speed);
            }
            break;
        }
    }
}

// Keeps where the texture's offset has to go.
void cTextureAnimRecord::SetOffset(COORD2* offset)
{
    mOffset = offset;
}

// More than one animation can move the same texture.
void cTextureAnims::SetOffset(const char* name, COORD2* offset)
{
    for (int i = 0; i < mNumRecords; ++i) {
        if (strcmp(mRecords[i].mName, name) == 0)
            mRecords[i].SetOffset(offset);
    }
}

// Saves the number of animations that are going on, and each of them.
int cTextureAnims::SavePose(unsigned int** stream)
{
    int count = 0;
    for (int i = 0; i < MAX_STARTED_ANIMS; ++i) {
        if (!mStarted[i].mIsOver)
            ++count;
    }
    unsigned int* out = *stream;
    cStadiumAnimsHeader header;
    header.mCount = count;
    *(cStadiumAnimsHeader*)out = header;
    out++;
    cStartedTextureAnim** started = (cStartedTextureAnim**)&out;
    for (int i = 0; i < MAX_STARTED_ANIMS; ++i) {
        if (!mStarted[i].mIsOver) {
            *(*started)++ = mStarted[i];
        }
    }
    *stream = out;
    return 1;
}

// The track has nothing to show.
void cTextureAnims::ClearTrack(int track)
{
    cPoseTrack* state = &mTracks[track];
    state->mFrom = 0;
    state->mTo = 0;
    state->mWeight = 0.0f;
}

// Keeps the two samples the track is between.
void cTextureAnims::SetTrack(int track, const unsigned int* from, const unsigned int* to, float weight)
{
    cPoseTrack* state = &mTracks[track];
    state->mFrom = from;
    state->mTo = to;
    state->mWeight = weight;
}

// The track shows what track 1 does.
void cTextureAnims::CopyTrack(int track)
{
    cPoseTrack* state = &mTracks[track];
    *state = mTracks[1];
}

// Takes the animations to show from the later of the track's samples.
void cTextureAnims::ApplyTrack(int track)
{
    cPoseTrack* state = &mTracks[track];
    const cStadiumAnimsHeader* in = (const cStadiumAnimsHeader*)state->mTo;
    for (int i = 0; i < MAX_STARTED_ANIMS; ++i) {
        mShown[i].mRecord = 0;
        mShown[i].mStartTime = 0.0f;
        mShown[i].mIsOver = 1;
    }
    if (in) {
        int count = MIN(in->mCount, MAX_STARTED_ANIMS);
        const cStartedTextureAnim* started = (const cStartedTextureAnim*)(in + 1);
        for (int i = 0; i < count; ++i)
            mShown[i] = started[i];
    }
}

// Only an animation that goes once has an end, when it has gone round in either direction.
bool cStartedTextureAnim::IsOver(float time)
{
    if (!mIsOver) {
        switch (mRecord->mEnd) {
        case seNONE:
            return true;
        case seLOOP:
        case sePINGPONG:
            return false;
        case seONCE: {
            float elapsed = time - mStartTime;
            if (elapsed * mRecord->mSpeedU > 1.0f || elapsed * mRecord->mSpeedV > 1.0f)
                return true;
            return false;
        }
        }
    }
    return true;
}

// An animation that goes back turns round after every whole number of rounds.
float cTextureAnimRecord::GetDirection(float time)
{
    switch (mEnd) {
    case seLOOP:
    case seONCE:
        return 1.0f;
    case sePINGPONG: {
        float rounds = time * mSpeedU;
        float direction = ((int)rounds & 1) == 0 ? 1.0f : -1.0f;
        return direction;
    }
    }
    return 0.0f;
}

// Shows one picture of each sheet that has this event. The scoreboard sets its digits with it.
void cTextureAnims::SetFrame(int event, int column, int row)
{
    for (int i = 0; i < mNumRecords; ++i) {
        if (mRecords[i].mEvent == event)
            mRecords[i].SetFrame(column, row);
    }
}
