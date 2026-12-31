// The way from one state of the animation graph to another.
unsigned int gStartEvent = 0;
unsigned int gEndEvent = 0;
unsigned int gLeaveCurrentEvent = 0;
unsigned int gConnectionTypeId = HashString("cConnection", 0);

// Registers the connection and initializes its shared boundary-state names.
cConnection::cConnection() : cAnimationConnection(gConnectionTypeId)
{
    gStartEvent = HashString("Start", 0);
    gEndEvent = HashString("End", 0);
    gLeaveCurrentEvent = HashString("LeaveCurrent", 0);
    mHasBlendTransitions = mTransitionsResolved = mDestination = 0;
}

// Exposes the fields the tuning registry can load.
void cConnection::Register()
{
    AddHash("to", &mDestination);
    AddParsable("transitions", "translist", &mTransitions, 0);
}

// Allocates a new record on the main heap.
cTunables* cConnection::Create()
{
    return new (cMemHeap::sMain) cConnection;
}

// Finds a registered connection by its name hash.
cConnection* cConnection::Find(unsigned int name)
{
    return (cConnection*) cTunablesList::Get()->Find(gConnectionTypeId, name, 0);
}

// Finds the first transition name registered for this key.
unsigned int cConnection::GetTransitionName(unsigned int key)
{
    return mTransitions.GetNameHash(key, 0);
}

// Resolves and inspects the connection's blend metadata only on first use.
void cConnection::ResolveTransitions()
{
    if (!mTransitionsResolved) {
        mTransitionsResolved = 1;
        cAnimPairList& transitions = mTransitions;
        transitions.Resolve(cTransition::GetTypeName());
        int count = transitions.Count();
        mHasBlendTransitions = 0;
        int index = count - 1;
        if (count) {
            do {
                cTransition* transition = (cTransition*)transitions.GetAt(index);
                mHasBlendTransitions = transition->GetBlendStart() > cTransition::kAtEvent;
            } while (!mHasBlendTransitions && index--);
        }
    }
}

// Resolves transition names before checking for an explicit blend start.
int cConnection::HasBlendTransitions()
{
    ResolveTransitions();
    return mHasBlendTransitions;
}

// Resolves transition names and returns the first transition for this key.
cTransition* cConnection::GetTransition(unsigned int key)
{
    ResolveTransitions();
    return (cTransition*)mTransitions.Get(key, 0);
}

// Invalidates the resolved transitions so they can be read again.
void cConnection::OnLoaded(unsigned int nameHash)
{
    mTransitionsResolved = 0;
}
