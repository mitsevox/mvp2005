// Stops the sound system when the game exits.
#include "snd/cmn/sndcmn.h"
#include "snd/satospkr.h"

// Restore the sound system when REAL invokes its registered shutdown callback.
void SNDREAL_exithandler()
{
    Snd::System::Restore();
}
