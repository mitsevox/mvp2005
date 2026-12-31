// An animation of the graph, and where the nodes of a skeleton are in it.
unsigned int gAnimationTypeId = HashString("cAnimation", 0);
int gNodePlaceCount = 0; // how many of the noted places are in use

// Where a node was in a frame of an animation, kept so that the animation need not be read again.
struct cNodePlace {
    cNodePlace() : mNext(0), mNode(-1) {}
    ~cNodePlace() {}

    enum { kCount = 1400 }; // how many places are noted at most

    void SetHeading(float heading) { mHeading = (signed char)(heading * (127.0f / 3.14159265f)); }
    float GetHeading() const { return mHeading * (3.14159265f / 127.0f); }

    short mNext;            // 0x0 the animation's next one, -1 at the end
    short mFrame;           // 0x2
    signed char mNode;      // 0x4 -1 for a free one
    signed char mHeading;   // 0x5
    signed char mHeight;    // 0x6 in inches
    short mX;               // 0x8
    short mZ;               // 0xA
};
cNodePlace gNodePlaces[cNodePlace::kCount];

// Starts without a name, a connection or a known length.
cAnimation::cAnimation() : cAnimAsset(gAnimationTypeId)
{
    mFirstPlace = -1;
    mFrameCount = 0;
    mConnectionsResolved = 0;
    mStartsAtZero = 0;
    mAnimName = 0;
    mAnimInfo = 0;
}

// Registers the two animation identifiers and its keyed connection list.
void cAnimation::Register()
{
    AddHash("animname", &mAnimName);
    AddHash("animfullname", &mAnimFullName);
    AddParsable("connectionlist", "conlist", &mConnections, 0);
}

// Releases the connection list with the record.
cAnimation::~cAnimation()
{
}

// Invalidates cached connection resolution.
void cAnimation::OnLoaded(unsigned int nameHash)
{
    mConnectionsResolved = 0;
}

// The registry creates animation records on the main heap.
cTunables* cAnimation::Create()
{
    return new (cMemHeap::sMain) cAnimation;
}

// Copies the whole record; both share the connection list.
void cAnimation::CopyTo(cAnimation* destination)
{
    *destination = *this;
}

// Resolves the connection keys and binds the animation metadata on demand.
void cAnimation::ResolveConnections()
{
    if (!mConnectionsResolved) {
        cAnimPairList& connections = mConnections;
        connections.Resolve(cConnection::GetTypeName());
        mConnectionsResolved = 1;
        mAnimInfo = cAnimInfo::Find(mAnimFullName);
        cHashTable* map = connections.mMap;
        if (map) {
            cAnimationRegistryMapper mapper;
            map->RemapHashes(mapper);
        }
    }
}

// Asks the game for the animation's length the first time.
int cAnimation::GetFrameCount()
{
    if (!mConnectionsResolved)
        ResolveConnections();
    if (!mFrameCount)
        mFrameCount = (int)gAnimationProvider->QueryAnimationDuration(GetAnimName());
    return mFrameCount;
}

// Resolves connection names before looking for a keyed edge.
cConnection* cAnimation::FindConnection(unsigned int key)
{
    ResolveConnections();
    return (cConnection*)mConnections.Get(key, 0);
}

// Gives the name, the settings and the fit of the animation. It is always one record.
int cAnimation::Describe(cWarpPlayback* playback, int capacity)
{
    if (capacity) {
        playback->mAnimName = GetAnimName();
        playback->mInfo = GetAnimInfo();
        playback->mEvents = &playback->mInfo->GetEvents();
        return 1;
    }
    return 0;
}

// Where one node is in a whole frame is noted, so that asking for it again is quick. When option 1
// is set, the places are taken from where the hips are in the first frame.
int cAnimation::GetNodePositions(cChooseContext* context, int count, int* nodes, float time,
                                 COORD3* positions, float* angles, int option)
{
    COORD3 position;
    short index = mFirstPlace;
    short* link = &mFirstPlace;
    int found = 0;
    cNodePlace* place = 0;
    int first = 0;
    if (mStartsAtZero && time == 0.0f && nodes[0] == context->GetHipsNodeIndex()) {
        if (positions)
            *positions = gZeroCoord3;
        if (angles)
            *angles = 0.0f;
        if (count == 1)
            return 1;
        --count;
        ++nodes;
        if (positions)
            ++positions;
        if (angles)
            ++angles;
        first = -1;
    }
    if (count == 1) {
        if (index != -1)
            place = &gNodePlaces[index];
        while (index != -1 && !found && time >= place->mFrame) {
            if (nodes[0] == place->mNode && time == place->mFrame) {
                found = 1;
            } else {
                link = &place->mNext;
                index = *link;
                place = &gNodePlaces[index];
            }
        }
    }
    if (count) {
        if (!found) {
            int mirrored = 0;
            place = &gNodePlaces[gNodePlaceCount];
            ResolveConnections();
            if (mAnimInfo->IsMirrored() || context->IsFlipped())
                mirrored = 1;
            COORD4 quats[6];
            ((cWarpObject*)context->GetAuxiliaryAnimationNode())
                ->SampleNodes(mAnimName, count, nodes, time, mirrored,
                              positions ? positions : &position, quats, 0, 0, 0, 0.0f, 1);
            if (positions)
                position = *positions;
            float heading = QuaternionRoll(AsQuat(quats[0]));
            place->SetHeading(heading);
            place->mX = (short)position.x;
            place->mHeight = (signed char)position.y;
            place->mZ = (short)position.z;
            if (time == 0.0f &&
                (nodes[0] == context->GetHipsNodeIndex() ||
                 nodes[0] == context->GetTrajectoryNodeIndex()) &&
                Abs(place->GetHeading()) < 0.1f &&
                position.x * position.x + position.z * position.z < 9.0f) {
                mStartsAtZero = 1;
                if (positions)
                    *positions = gZeroCoord3;
                if (angles)
                    *angles = 0.0f;
            } else {
                if (angles)
                    *angles = place->GetHeading();
                if (positions) {
                    positions->x = place->mX;
                    positions->y = place->mHeight;
                    positions->z = place->mZ;
                }
                short frame = (short)(time + 0.0001f);
                if (Abs(time - frame) < 0.0001f && count == 1 && !(option & 2) &&
                    gNodePlaceCount + 1 < cNodePlace::kCount) {
                    if (!gNodePlaceCount) {
                        for (int i = 0; i < cNodePlace::kCount; ++i)
                            gNodePlaces[i].mNode = -1;
                    }
                    index = gNodePlaceCount;
                    place->mNext = *link;
                    *link = index;
                    place->mNode = nodes[0];
                    place->mFrame = frame;
                    ++gNodePlaceCount;
                }
            }
        } else {
            if (positions) {
                positions->x = place->mX;
                positions->y = place->mHeight;
                positions->z = place->mZ;
            }
            if (angles)
                *angles = place->GetHeading();
        }
    }
    if (option & 1) {
        COORD3 start;
        float startAngle;
        GetNodePosition(context, context->GetHipsNodeIndex(), 0.0f, &start, &startAngle, 0);
        if (angles)
            *angles -= startAngle;
        if (positions) {
            for (int i = first; i < count; ++i) {
                SubtractFrom(positions[i], start);
            }
        }
    }
    return 1;
}
