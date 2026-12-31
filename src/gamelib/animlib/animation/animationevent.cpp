// The events that an animation tells of while it plays.

// An empty event list owns no entry array.
cAnimationEventList::cAnimationEventList()
    : mCount(0), mEntries(0)
{
}

// Releases the list's separately allocated marker records.
cAnimationEventList::~cAnimationEventList()
{
    delete[] mEntries;
}

// Reads the events: how many there are, then each one's class, name, time and duration. They are
// put in the order they happen.
void cAnimationEventList::Parse(const char* text, int size)
{
    mCount = atoi(text);
    if (mEntries) {
        delete[] mEntries;
        mEntries = 0;
    }
    if (mCount)
        mEntries = new ((cMemHeap*)((unsigned int)cMemHeap::sMain | 0x100)) cAnimationEventEntry[mCount];
    const char* cursor = text;
    int remaining = size;
    const char* token;
    int tokenLength;
    SplitToken(&cursor, &remaining, '#', &token, &tokenLength);
    int i;
    for (i = 0; i < mCount; ++i) {
        SplitToken(&cursor, &remaining, ',', &token, &tokenLength);
        mEntries[i].mEventType = HashString(token, tokenLength);
        SplitToken(&cursor, &remaining, ',', &token, &tokenLength);
        mEntries[i].mName = HashString(token, tokenLength);
        SplitToken(&cursor, &remaining, ',', &token, &tokenLength);
        mEntries[i].mTime = atof(token);
        SplitToken(&cursor, &remaining, '#', &token, &tokenLength);
        mEntries[i].mDuration = atof(token);
    }
    i = 0;
    while (i < mCount - 1) {
        if (mEntries[i].mTime > mEntries[i + 1].mTime) {
            // Not a swap: both places get the later entry, and the earlier one is lost.
            cAnimationEventEntry entry;
            entry = mEntries[i + 1];
            mEntries[i + 1] = entry;
            mEntries[i] = entry;
            if (i > 0)
                --i;
        } else {
            ++i;
        }
    }
}

// Fills in where each limb is just before its event is handled.
void cAnimationEventList::DispatchEvents(cLibNode* target, const int* indices, int count,
                                         cNodeSource* nodes, cLibNode* listener)
{
    int boundary = gAnimationEndEvent;
    for (int i = 0; i < count; ++i) {
        if (indices[i] == kEnded) {
            listener->HandleEvent(boundary, 0, 0);
        } else if (indices[i] == kStartedOver) {
            listener->HandleEvent(boundary, 0, 1);
        } else {
            cAnimationEvent* event = GetEvent(indices[i]);
            if (event) {
                cAnimationTransformEvent* placed = event->GetTransformEvent();
                if (nodes && placed) {
                    COORD3 position;
                    if (placed->UseLimbTransform()) {
                        cQuat orientation;
                        nodes->GetNode(placed->GetTransformLimb(), &position, 0,
                                       (COORD4*)&orientation);
                        placed->SetOrientation(orientation);
                        placed->SetPosition(position);
                    } else {
                        nodes->GetNode(placed->GetTransformLimb(), &position, 0, 0);
                        placed->SetPosition(position);
                    }
                }
                event->Dispatch(target, listener, mEntries[indices[i]].mTime,
                                mEntries[indices[i]].mDuration);
            }
        }
    }
}

// Returns the tuning record for the event stored at this index.
cAnimationEvent* cAnimationEventList::GetEvent(int index)
{
    cTunablesList* list = cTunablesList::Get();
    return (cAnimationEvent*)list->Find(mEntries[index].mEventType, mEntries[index].mName, 0);
}

// Finds the first event of a requested type.
int cAnimationEventList::FindEventType(unsigned int type)
{
    for (int index = 0; index < mCount; ++index) {
        if (mEntries[index].mEventType == type) {
            return index;
        }
    }
    return -1;
}

// Sends the event's code and record to the playback target and optional listener.
void cAnimationEvent::Dispatch(cLibNode* target, cLibNode* listener, float, float)
{
    RaiseEvent(target, GetEventType(), this, 1, listener);
}
