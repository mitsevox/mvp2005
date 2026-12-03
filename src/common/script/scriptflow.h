#ifndef SCRIPT_FLOW_H
#define SCRIPT_FLOW_H

#include "scriptcommand.h"
#include "scriptcommandcontext.h"

class cPlayerAction;

void SubmitScriptAction(cPlayer* player, cPlayerAction* action);

// Starts another named script in a spare playback context.
class cSpawnProcess : public cScriptCommand {
public:
    cSpawnProcess();
    virtual ~cSpawnProcess();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Slot8();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    unsigned int mScript; // Named script to start.
};

// Requests simulation through the end of the current play.
class cSimToEndOfPlay : public cScriptCommand {
public:
    cSimToEndOfPlay();
    virtual ~cSimToEndOfPlay();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Slot8();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);
    virtual int Update(cScriptCommandContext*, int, float, float, float);
};

// Receives the existing argument-script action from the play manager.
class cPlayManagerArgumentScript : public cScriptCommand {
public:
    cPlayManagerArgumentScript();
    virtual ~cPlayManagerArgumentScript();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);
    virtual int Update(cScriptCommandContext*, int, float, float, float);
};

// In progress. The control tracks and parsable field preceding the actor tracks are unmodeled.
class cScript : public cTunables {
public:
    cScript();
    virtual ~cScript();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Slot8();

    static cScript* Find(unsigned int name);
    cScriptTrackSequence* GetActorTrackSequence(int track);
    bool GetActorTrackEnabled(int track);
    int GetActorTrackSelector(int track);

private:
    struct ActorTrack {
        bool mEnabled;
        int mActorSelector;
        cScriptTrackSequence mSequence;
    };

    unsigned char mRecordData[0x24]; // 0x04: control tracks and parsable field
    ActorTrack mActorTracks[13];    // 0x28: one record per actor track
};

// Queues a named script as a subroutine.
class cGosub : public cScriptCommand {
public:
    cGosub();
    virtual ~cGosub();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext* context, int, float, float, float);
    virtual int Update(cScriptCommandContext* context, int track, float, float, float);

private:
    unsigned int mScript;       // Registered script name hash.
};

// Queues a transfer to a named script.
class cGoto : public cScriptCommand {
public:
    cGoto();
    virtual ~cGoto();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext* context, int, float, float, float);
    virtual int Update(cScriptCommandContext*, int, float, float, float);

private:
    unsigned int mScript;       // Registered script name hash.
};

// Restarts the current script track.
class cLoop : public cScriptCommand {
public:
    cLoop();
    virtual ~cLoop();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext* context, int track, float, float, float);
};

// Delays script playback by a minimum interval or a single tick.
class cPause : public cScriptCommand {
public:
    cPause();
    virtual ~cPause();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);
    virtual int Update(cScriptCommandContext*, int, float, float, float);
    virtual float GetRemainingTime(float elapsed);

private:
    float mMinSeconds;          // Registered lower limit in seconds.
    bool mOnlyOneTick;          // Selects the single-tick pause.
};

// Sets a randomly chosen wait goal between two configured durations.
class cScriptWaitGoal : public cScriptCommand {
public:
    cScriptWaitGoal();
    virtual ~cScriptWaitGoal();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    float mMinSeconds;          // Registered low end of the duration.
    float mMaxSeconds;          // Registered high end of the duration.
    float mSeconds;             // Duration selected when the command begins.
};

// In progress. Waits for a script event or a suitable break in play.
class cWait : public cScriptCommand {
public:
    cWait();
    virtual ~cWait();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);
    virtual int Update(cScriptCommandContext*, int, float, float, float);

private:
    int mEvent;                 // Registered event selection.
    float mTimeOffset;          // Registered offset in seconds.
    bool mWaitForSuitableBreak; // Requires a suitable break in play.
    char mPad10[4];             // Last allocation word is unresolved.
};

// Waits for the current actor animation.
class cWaitForAnimation : public cScriptCommand {
public:
    cWaitForAnimation();
    virtual ~cWaitForAnimation();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual int Update(cScriptCommandContext*, int, float, float, float);
};

// Requests the animation banks named by the script.
class cScriptLoadAnimations : public cScriptCommand {
public:
    cScriptLoadAnimations();
    virtual ~cScriptLoadAnimations();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);
    virtual int Update(cScriptCommandContext*, int, float, float, float);

private:
    char mBankToLoad[3][10];     // Three nine-character names plus terminators.
};

#endif
