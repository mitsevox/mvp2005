#ifndef SCRIPT_REPLAY_H
#define SCRIPT_REPLAY_H

#include "common/script/scriptcommand.h"
#include "common/spline.h"

// Winds the replay to a moment and sets how fast it plays.
class cScriptReplay : public cScriptCommand {
public:
    cScriptReplay();
    // Releases the replay speed curve and command tuning record.
    virtual ~cScriptReplay() {}
    virtual void Register();
    // Names the replay script command.
    virtual const char* GetName() { return "cScriptReplay"; }
    // Identifies replay commands in the tuning list.
    virtual unsigned int GetTypeId() { return 0x2916F5EA; }
    virtual cTunables* Create();
    virtual void OnLoaded(unsigned int nameHash);
    virtual void Begin(cScriptCommandContext*, int, float, float, float);
    virtual int Update(cScriptCommandContext*, int, float, float, float);

private:
    bool mSeek;
    bool mUseEvent;
    int mEvent;
    float mDeltaTime;
    float mPlaybackSpeed;
    bool mUseSplineSpeed;
    cSpline mSpeedSpline;
};

#endif
