// How one animation blends into the next.
unsigned int gTransitionTypeId = HashString("cTransition", 0);

// Starts with no transition markers and zero blend timing.
cTransition::cTransition() : cTunables(gTransitionTypeId)
{
    mToOffset = 0.0f;
    mBlendDuration = 0.0f;
    mBlendFunction = 0;
    mBlendStart = kAtEvent;
    mToEvent = 0;
    mFromEvent = 0;
}

// Exposes the fields the tuning registry can load.
void cTransition::Register()
{
    AddHash("fromevent", &mFromEvent);
    AddHash("toevent", &mToEvent);
    AddFloat("blendduration", &mBlendDuration, 0, 0);
    AddFloat("tooffset", &mToOffset, 0, 0);
    AddInt("blendingfunction", &mBlendFunction, 0, 0);
    AddInt("blendstart", &mBlendStart, 0, 0);
}

// Allocates a new record on the main heap.
cTunables* cTransition::Create()
{
    return new (cMemHeap::sMain) cTransition;
}

// Returns the four settings that control blend timing.
void cTransition::GetBlend(float* duration, float* offset, int* start, int* function)
{
    *duration = mBlendDuration;
    *offset = mToOffset;
    *start = mBlendStart;
    *function = mBlendFunction;
}
