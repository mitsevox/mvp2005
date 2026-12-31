// A state of the animation graph.
unsigned int gStateTypeId = HashString("cState", 0);

// Starts without connections or warps, in the default action state.
cState::cState() : cAnimRecord(gStateTypeId)
{
    mWarpCount = 0;
    mConnectionsResolved = 0;
    mActionState = gDefaultActionState;
    mAbsTrans = false;
    mSnapDefault = false;
    mIsGameState = false;
    mNameHash = 0;
}

// Links state properties and owned record lists to the tuning parser.
void cState::Register()
{
    AddBool("isgamestate", &mIsGameState, 0, 0);
    AddParsable("path", "path", &mPairs, 0);
    AddHash("chooserlist", &mChooserListName);
    AddParsable("w", "warplist", this, 0);
    AddBool("abstrans", &mAbsTrans, "0,1", "0");
    AddBool("snapdefault", &mSnapDefault, "0,1", "0");
    AddEnum("ActionState", &mActionState, gLibraryActionStateNames, 0);
}

// Releases the connection list with the record.
cState::~cState()
{
}

// Looks up an animation state by its record-name hash.
cState* cState::Find(unsigned int nameHash)
{
    return (cState*)cTunablesList::Get()->Find(gStateTypeId, nameHash, 0);
}

// The registry creates graph states on the main heap.
cTunables* cState::Create()
{
    return new (cMemHeap::sMain) cState;
}

// Copies the whole record; CopyOwnedDataTo then gives the copy its own lists.
void cState::CopyTo(cState* destination)
{
    *destination = *this;
}

void cState::OnLoaded(unsigned int nameHash)
{
    mNameHash = nameHash;
}

// Copies the connection list so both states own their maps.
void cState::CopyOwnedDataTo(cTunables* destination)
{
    static_cast<cState*>(destination)->mPairs.CopyFrom(mPairs);
}

// Returns the resolved connections for a state key.
int cState::FindConnections(unsigned int key, cTunables** connections, int capacity)
{
    if (!mConnectionsResolved) {
        mConnectionsResolved = 1;
        cAnimPairList& pairs = mPairs;
        pairs.Resolve(GetName());
    }
    return mPairs.Collect(key, connections, capacity);
}

// Appends comma-separated warp names while this state has room to store them.
void cState::Parse(const char* text, int size)
{
    const char* name;
    int length;
    while (SplitToken(&text, &size, ',', &name, &length), length) {
        if (mWarpCount < 3) {
            unsigned int hash = HashString(name, length);
            mWarpNames[mWarpCount++] = hash;
        }
    }
}
