#ifndef SCRIPT_COMMAND_CONTEXT_H
#define SCRIPT_COMMAND_CONTEXT_H

class cPlayer;
class cScene;

// In progress. The script executor's preceding track and state storage is unresolved.
class cScriptCommandContext {
public:
    void RestartTrackStep(int track);
    void AdvanceTrackStep(int track);
    void QueueAnimationBank(const char* name);
    cPlayer* GetTrackPlayer(int track);

    char mPad0[0xA14];              // Track and executor state before the queued transfers.
    unsigned int mPendingGoto;     // A script hash to enter without keeping the current script.
    unsigned int mPendingGosub;    // A script hash to enter as a subroutine.
    char mPadA1C[0x30];            // Executor state before the attached scene.
    cScene* mScene;                // Scene used by actor-slot lookups.
    char mPadA50[0xC];             // Unmodeled tail of the 0xA5C-byte context.
};

#endif
