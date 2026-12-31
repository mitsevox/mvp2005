// The way from one state of the animation graph to one that a chooser picks.
unsigned int gConduitTypeId = HashString("cConduit", 0);

// Starts with empty transition and chooser caches.
cConduit::cConduit() : cAnimationConnection(gConduitTypeId)
{
    mHasBlendTransitions = mTransitionsResolved = 0;
    mChooser = 0;
}

// Exposes the fields the tuning registry can load.
void cConduit::Register()
{
    AddParsable("transitions", "translist", &mTransitions, 0);
    AddParsable("path", "path", &mPaths, 0);
    AddHash("chooserlist", &mChooserName);
}

// Allocates a new record on the main heap.
cTunables* cConduit::Create()
{
    return new (cMemHeap::sMain) cConduit;
}

// Finds the first transition name registered for this key.
unsigned int cConduit::GetTransitionName(unsigned int key)
{
    return mTransitions.GetNameHash(key, 0);
}

// Resolves and inspects the conduit blend metadata only on first use.
void cConduit::ResolveTransitions()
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
int cConduit::HasBlendTransitions()
{
    ResolveTransitions();
    return mHasBlendTransitions;
}

// Resolves transition names and returns the first transition for this key.
cTransition* cConduit::GetTransition(unsigned int key)
{
    ResolveTransitions();
    return (cTransition*)mTransitions.Get(key, 0);
}

// Invalidates the resolved transitions so they can be read again.
void cConduit::OnLoaded(unsigned int nameHash)
{
    mTransitionsResolved = 0;
}

// Asks the chooser where to go: to the state it picks, or else along the path for this key.
unsigned int cConduit::GetDestination(unsigned int key, cChooseContext* context)
{
    if (!mChooser)
        mChooser = (cChooser*)cTunablesList::Get()->FindValue(mChooserName);
    cChoice choice;
    mChooser->Choose(&choice, context, 0, 0);
    if (choice.mAssetCount != 1)
        return mPaths.GetNameHash(key, 0);
    return choice.mAssets[0]->GetState()->mNameHash;
}
