// The baserunning AI allocated by the scene's AI manager. The class name comes from the
// runnerai.cpp path; the base and the two virtual entries come from its constructor and vtable.
// In progress: some of the fields and the implementation of the destructor are still unknown.
#ifndef RUNNERAI_H
#define RUNNERAI_H

#include "common/ai/general/aibase.h"
#include "realcore/realmath.h"

class cPlayer;
class cRunnerAIPrivate;
class cScene;

class cRunnerAI : public cAIBase {
public:
    cRunnerAIPrivate* mPrivate;   // 0x04 the runner AI state this object owns
    char mPad8[0x1C];             // 0x08 runner AI fields unused by these methods

    virtual void Update();
    virtual ~cRunnerAI();

    cScene* GetScene();
    void UpdateRunners();
    void ClearAssignments();
    cPlayer* GetSelectedRunner();
    void StartWindup();
    void StartPitchInAir(const COORD3&);
    void ResetRunnerOnBase(cPlayer* runner);
    void ClearWindupAssignment();
    void ResetRunnersOnBase();
    int GetAdvanceBase(cPlayer* runner);
    bool IsPickoff(cPlayer*);
    void RemoveRunner(cPlayer* runner, cPlayer*, int);
    void StartBallInPlay();
    void EndPlay();
    int HasStealStarted();
    int GetPhase();
    void AddFielderPlayInjury(cPlayer* runner);
    int GetLeadSteps(cPlayer* runner);
    bool IsStealInProgress(cPlayer* runner);
    cPlayer* GetRunnerStealingTo(int base);
    float GetRunDelay(cPlayer* runner);
    void RestoreRunnerToBase(cPlayer* runner);
};

#endif
