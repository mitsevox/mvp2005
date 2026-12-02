#ifndef SCRIPT_CONDITIONS_H
#define SCRIPT_CONDITIONS_H

#include "scriptcommand.h"
#include "scriptcommandcontext.h"

// Starts an actor's nested sequence when a configured odds check succeeds.
class cActorScriptConditional : public cScriptCommand {
public:
    cActorScriptConditional();
    virtual ~cActorScriptConditional();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    bool mOnOdds;
    float mOddsValue;
    cScriptTrackSequence mSequence;
};

// Selects a nested sequence using game and player conditions.
class cGeneralScriptConditional : public cScriptCommand {
public:
    cGeneralScriptConditional();
    virtual ~cGeneralScriptConditional();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);

private:
    bool mOnOdds;
    float mOddsValue;
    bool mOnHandedness;
    int mHand;
    int mHandActor;
    bool mOnPos;
    bool mOnHitDest;
    int mPosActor;
    int mPos;
    bool mOnStarLevel;
    int mStarLevelActor;
    bool mIsStar;
    bool mOnStarHead;
    int mStarHeadActor;
    bool mIsStarHead;
    bool mOnDugout;
    bool mIsHomeDugout;
    bool mOnOffensiveController;
    bool mIsHuman;
    cScriptTrackSequence mSequence;
};

// Calls one of up to eight enabled script subroutines.
class cGosubRandom : public cScriptCommand {
public:
    cGosubRandom();
    virtual ~cGosubRandom();
    virtual void Register();
    virtual const char* GetName();
    virtual unsigned int GetTypeId();
    virtual cTunables* Create();
    virtual void Begin(cScriptCommandContext*, int, float, float, float);
    virtual int Update(cScriptCommandContext*, int, float, float, float);

private:
    // One selectable script name and its enable flag.
    struct ScriptOption {
        // An unconfigured choice cannot enter a subroutine.
        ScriptOption() : mEnabled(false), mScript(0)
        {
        }

        bool mEnabled;
        unsigned int mScript;
    };

    ScriptOption mOptions[8];
};

#endif
