#ifndef SCRIPT_RECORD_H
#define SCRIPT_RECORD_H

#include "common/script/scriptcommandcontext.h"
#include "common/script/scriptcommand.h"

class cPlayerAction;

// The choices the script editor shows for the idle goal.
extern int gIdleUrgency;
extern int gIdleIntensity;
extern int gIdleAccuracy;

void SubmitScriptAction(cPlayer* player, cPlayerAction* action);
void ResolveIdleGoalSettings(int& urgency, int& intensity, int& accuracy);

// The tuning records a script brings along. Only the tuning tools use the list; the game skips it.
class cScriptAssetList : public cParsable {
public:
    cScriptAssetList() {}
    virtual void Parse(const char*, int) {}
    virtual ~cScriptAssetList() {}
};

// One script: the commands that direct the cameras by the clock, the ones that run one after
// another, and a list for each of up to thirteen actors.
class cScript : public cTunables {
public:
    cScript();
    virtual ~cScript();
    virtual void Register();
    // The name the script records are registered under in the tuning list, and its key there.
    virtual const char* GetName() { return "cScript"; }
    virtual unsigned int GetTypeId() { return 0x916112DD; }
    virtual cTunables* Create();
    virtual void OnLoaded(unsigned int nameHash);

    static cScript* Find(unsigned int name);
    cScriptTrackSequence* GetActorTrackSequence(int track);
    bool GetActorTrackEnabled(int track);
    int GetActorTrackSelector(int track);
    cScriptTrackSequence* GetCameraList() { return &mCameraList; }
    cScriptTrackSequence* GetFunctionList() { return &mFunctionList; }

private:
    struct ActorTrack {
        ActorTrack() : mEnabled(false), mActorSelector(-1) {}

        bool mEnabled;
        int mActorSelector;
        cScriptTrackSequence mSequence;
    };

    cScriptTrackSequence mCameraList;   // 0x04: commands that start at a set time
    cScriptTrackSequence mFunctionList; // 0x14: commands that wait for the one before them
    cScriptAssetList mAssets;           // 0x24
    ActorTrack mActorTracks[13];    // 0x28: one record per actor track
};

#endif
