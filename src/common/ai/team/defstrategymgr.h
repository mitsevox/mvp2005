// defstrategymgr.h: the defense's strategy choices as the fielders read them. The file and class
// names are ours, by analogy with EA's offstrategymgr.cpp; no defstrategymgr path is in the binary.
// Owner: the ai_all object (the functions are in it); other objects add only what they call.
#ifndef DEFSTRATEGYMGR_H
#define DEFSTRATEGYMGR_H

#include "common/ai/team/teamai.h"

// In progress: some alignment and coverage modes remain unresolved. The 0x8065FCA8 table
// and constructor at 0x801A9610 identify the team AI base.
class cDefStrategyMgr : public cTeamAI {
public:
    cDefStrategyMgr(cAIManager* manager, cTPScene* scene);
    virtual ~cDefStrategyMgr();

    void Init();
    void EnterGame();
    void Restart();
    void ResetForPlay();
    void ClearCoverageOverrideForPlay();
    void ResetForDefensivePlay();
    void RefreshDefaultAlignments();
    void UpdateForPlay();

    void SetCoverageOverride(int enabled, int base);
    void SetCoverageMode(int mode);
    int GetCoverageFielder(int base);
    int GetCoverageJobIndex(int position);

    // The chosen infield alignment, an index into gInfieldAlignmentNames.
    int GetInfieldAlignment();
    // The chosen infield override, an index into gInfieldOverrideNames.
    int GetInfieldOverride();
    // The chosen outfield alignment, an index into gOutfieldAlignmentNames.
    int GetOutfieldAlignment();
    // The outfield depth setting cOutfieldStrategyCoords::GetCoords takes.
    int GetOutfieldDepth();
    // A job number for the infielder at position (2 to 5); 1 for anyone else.
    int GetFielderJob(int position);

    // Selects the infield alignment for one team.
    void SetInfieldAlignment(int side, int alignment);
    // Selects the infield override for one team.
    void SetInfieldOverride(int side, int alignment);
    // Selects the outfield alignment for one team.
    void SetOutfieldAlignment(int side, int alignment);
    // Selects the outfield depth for one team.
    void SetOutfieldDepth(int side, int depth);

private:
    int ResolveInfieldAlignment(int alignment);
    int ResolveInfieldOverride(int alignment);
    int ResolveOutfieldAlignment(int alignment);
    int ResolveOutfieldDepth(int alignment, int depth);

    // Gives all four infielders the same starting job before individual assignments.
    void SetAllInfieldJobs(int job);
    // Reads the job used when assigning coverage of the indicated base.
    int GetBaseCoverageJob(int base);
    // Clears computed and previous alignment choices for the next initialization.
    void ClearAlignments();

    void Reset(int allTeams);
    void ApplyStandardAlignments();
    void SetDefaultAlignments(int allTeams);
    int GetMiddleCoverageFielder();
    int CalculateOutfieldDepth();
    int IsBatterAdjustmentHigh();
    int IsBatterAdjustmentLow();
    int ShouldUseExtremeShift();
    int ShouldUseSprayAlignment();
    int ShouldUsePullHitterAlignment();
    void DetectAlignmentChanges();
    void ClearBaseCoverageJobs();
    void ResetCoverageOverride();
    void UpdateCoverageOverride();

    int mDefaultInfield;         // 0x0C value used for automatic alignment
    int mDefaultInfieldOverride; // 0x10 value used for automatic override
    int mInfieldJobs[4];         // 0x14 jobs for positions 2..5
    int mDefaultOutfield;        // 0x24 value used for automatic alignment
    int mDefaultOutfieldDepth;   // 0x28 value used for automatic depth
    int mBaseCoverageJobs[3];    // 0x2C jobs assigned for the three bases
    int mInfieldAlignments[2];   // 0x38 per-side alignment choices
    int mInfieldOverrides[2];    // 0x40 per-side override choices
    int mOutfieldAlignments[2];  // 0x48 per-side alignment choices
    int mOutfieldDepths[2];      // 0x50 per-side depth choices
    int mPreviousInfield;        // 0x58 previous alignment choice
    int mPreviousInfieldOverride; // 0x5C previous override choice
    int mPreviousOutfield;       // 0x60 previous outfield alignment
    int mPreviousOutfieldDepth;  // 0x64 previous outfield depth
    int mCoverageMode;           // 0x68 effective base coverage mode
    int mCoverageBase;           // 0x6C selected base, or -1 for no restriction
    int mCoverageOverride;       // 0x70 an active manual coverage override
    int mOverrideBase;           // 0x74 base selected by the override
    int mRequestedCoverageMode;  // 0x78 pending coverage mode
    float mCoverageModeTime;     // 0x7C when the pending mode was requested, in seconds
};

// Whether a GetFielderJob result is anything other than 1, the alignment's ordinary spot.
inline bool IsSpecialJob(int job) { return job != 1; }

#endif
