// What the game gives the library when it starts.

class cGameLoop;

cTuningArchiveAccess* gTuningArchiveAccess = 0;
cGameLoop* gLibraryGameLoop = 0;
cCurveInterpolator* gCurveInterpolator = 0;
cAnimationProvider* gAnimationProvider = 0;
int gAnimationEndEvent = 1;
int gDefaultActionState = 0;
const char* gLibraryActionStateNames = 0;

// How many settings one tuning record can have, and how many records each table has room for.
int gTuningMemberCapacity = 1000;
int gDefaultTableCapacity = 0;
int gPrimaryTableCapacity = 0;
int gSecondaryTableCapacity = 0;
int gFallbackTableCapacity = 0;
int gCompanionTableCapacity = 0;

// Sets the per-record workspace capacity before loading any tables.
void ConfigureTuningMemberCapacity(int capacity)
{
    gTuningMemberCapacity = capacity;
    AllocateTuningMembers(capacity);
}
