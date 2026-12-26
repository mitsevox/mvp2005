// The baserunning AI allocated by the scene's AI manager. The class name comes from the
// runnerai.cpp path; the base and the two virtual entries come from its constructor and vtable.
// In progress: some of the field roles are still unknown.
#ifndef RUNNERAI_H
#define RUNNERAI_H

#include "common/ai/general/aibase.h"
#include "realcore/realmath.h"

class cAIManager;
class cPickoffThrowEvent;
class cPlayer;
class cPlayerAction;
class cRunnerAIPrivate;
class cTPScene;

class cRunnerAI : public cAIBase {
public:
    cRunnerAIPrivate* mPrivate;   // 0x04 the runner AI state this object owns
    int mUnk8;                   // 0x08 initialized to 1 when the runner AI resets
    int mUnkC;                   // 0x0C cleared on reset
    cAIManager* mManager;        // 0x10 manager passed at construction
    int mUnk14;                  // 0x14 cleared with the reference runner
    cPlayer* mUnk18;             // 0x18 reference player supplied by the fielder
    bool mRunAuditor;            // 0x1C the debug menu's "Run Auditor"; nothing found so far reads it
    int mUnk20;                  // 0x20 set to -1 on reset

    cRunnerAI(cAIManager* manager, cTPScene* scene);
    virtual void EnterGame();
    virtual ~cRunnerAI();

    cTPScene* GetScene();
    void UpdateRunners();
    void SetRunFlag(int flag);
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
    void FinishPlay();
    int HasStealStarted();
    int GetPhase();
    void AddFielderPlayInjury(cPlayer* runner);
    int GetLeadSteps(cPlayer* runner);
    bool IsStealInProgress(cPlayer* runner);
    cPlayer* GetRunnerStealingTo(int base);
    float GetRunDelay(cPlayer* runner);
    void RestoreRunnerToBase(cPlayer* runner);
    void ClearBatterMove(cPlayer* runner, int);
    void CompleteLead(cPlayer* runner, int style);
    void RemoveRunnersFromPlay();
    void RemoveRunnerFromPlay(cPlayer* runner, int reason);
    bool HasBaseCommand(cPlayer* runner);
    bool IsFirstRunnerNearSecondForOut(cPlayer* runner, int reason);
    void OnBatterRunDecision(int finishPlay, int);
    void CheckFirstRunnerForOut();
    void SetRunOutState(int state);
    void Reset();
    void DrawDebugText();
    void StartBatterRunning();
    void Restart();
    void Unk80258E64();
    void SetReferencePlayer(cPlayer* player);
    void ClearReferencePlayer();
    void Unk802591CC(const void*);
    void ClearPlay();
    void GetBasePair(cPlayer* runner, int* current, int* next);
    bool GetBaseProgress(int slot, float* progress, int* current, int* next);
    void RefreshLeadTuning();
    cPlayer* GetLeadingRunnerBySlot();
    cPlayer* GetRunnerBehind(cPlayer* runner, int adjacentOnly);
    cPlayer* FindRunnerAhead(cPlayer* runner, bool trackedOnly);
    void ReleaseRunnerControl(cPlayer* runner);
    cPlayer* FindRunnerForMovementBase(int base);
    bool HasLivePlayCacheFlag(cPlayer* runner);
    bool HasRunnerBaseCacheEntry(cPlayer* runner);
    bool HasRunnerTrackingBase();
    bool HasRunnerAvailableForBaseCommand();
    bool HasRunnerEligibleForBasePlay();
    bool ShouldBoostBatterRunner();
    void SetDugoutExit(cPlayer* runner, cPlayerAction* action);
    int RunPastSecondForOut(cPlayer* runner, int);
    void OnEvent8017B5F4(int event);
    void EndPlay(int code);
    void OnPitchBounce();
    void OnBallPutInPlay();
    void StartOfPlay();
    int RollBreakOnPickoff(cPlayer* runner, int leaning);
    void PlayPickoff(cPlayer* runner, int safe, int leaning);
    void OnPickoffThrow(const cPickoffThrowEvent* event);
    void TurnRundownRunner();
    void OnRunnerAtBase(cPlayer* runner, int base, int event);
    float EstimateRunnerTime(int slot, int base);
    cPlayer* FindClosestRunnerToBase(int base);
};

#endif
