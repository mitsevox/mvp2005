#ifndef GENERAL_SCRIPT_CONDITIONAL_H
#define GENERAL_SCRIPT_CONDITIONAL_H

#include "common/script/scriptcommand.h"
#include "common/script/scriptcommandcontext.h"

// The sides of the field that a condition can ask the hit for.
const char* gHitSideNames = "LEFTSIDE,RIGHTSIDE,";

// Selects a nested sequence using game and player conditions.
class cGeneralScriptConditional : public cScriptCommand {
public:
    cGeneralScriptConditional();
    // Releases the nested sequence when the general condition is discarded.
    virtual ~cGeneralScriptConditional() {}
    virtual void Register();
    // Supplies the general condition's tuning name.
    virtual const char* GetName() { return "cGeneralScriptConditional"; }
    // Identifies general conditions in the tuning registry.
    virtual unsigned int GetTypeId() { return 0x377EB5AF; }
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

#endif
