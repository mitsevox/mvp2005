// defstrategymgr.h: the defense's strategy choices as the fielders read them. The file and class
// names are ours, by analogy with EA's offstrategymgr.cpp; no defstrategymgr path is in the binary.
// Owner: the ai_all object (the functions are in it); other objects add only what they call.
#ifndef DEFSTRATEGYMGR_H
#define DEFSTRATEGYMGR_H

#include "common/ai/team/teamai.h"

// What an infielder has to do about the base next to them. EA names the four "ifd_none",
// "ifd_none", "ifd_coverbase" and "ifd_onbase" (the table at 0x8061CACC).
enum eInfieldDuty {
    kDutyUnset,
    kDutyNone,
    kDutyCoverBase, // play close enough to the base to take a throw there
    kDutyOnBase     // stand on it to hold the runner
};

// The alignments, as indexes into gInfieldAlignmentNames, gInfieldOverrideNames and
// gOutfieldAlignmentNames. Where there are two of a kind the second is for a left-handed batter.
enum eInfieldAlignment {
    kInfieldUnset,
    kInfieldAutomatic,
    kInfieldStandard,
    kInfieldSlapHitter = 4,
    kInfieldPullHitter = 6,
    kInfieldSpray = 8,
    kInfieldIn,
    kInfieldDoublePlay,
    kInfieldBunt = 12,
    kInfieldBuntSecondTaken = 14,
    kInfieldExtremeShift
};

enum eInfieldOverride {
    kOverrideUnset,
    kOverrideAutomatic,
    kOverrideNone,
    kOverrideBaseHitBunt,
    kOverrideGuardLines
};

enum eOutfieldAlignment {
    kOutfieldUnset,
    kOutfieldAutomatic,
    kOutfieldStandard,
    kOutfieldSlapHitter = 4,
    kOutfieldPullHitter = 6,
    kOutfieldSpray = 8,
    kOutfieldBunt = 10,
    kOutfieldIn,
    kOutfieldExtremeShift
};

// The names of the last two are EA's debug text for them.
enum eOutfieldDepth {
    kDepthUnset,
    kDepthAutomatic,
    kDepthNormal,
    kDepthPlayDeep,
    kDepthPlayShallow
};

// Where the fielding team stands for each play, and who covers the bases.
class cDefStrategyMgr : public cTeamAI {
public:
    cDefStrategyMgr(cAIManager* manager, cTPScene* scene);
    virtual ~cDefStrategyMgr();

    void Init();
    void EnterGame();
    void Restart();
    void ResetForPlay();
    // Chooses where everyone stands for the next play.
    void SetUpForPlay();
    // Works out every fielder's spot for the choices made. Nothing is done with it in this build.
    void CheckFielderSpots();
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
    // What one team has chosen, the automatic setting included.
    int GetInfieldAlignment(int side) const { return mInfieldAlignments[side]; }
    int GetInfieldOverride(int side) const { return mInfieldOverrides[side]; }
    int GetOutfieldAlignment(int side) const { return mOutfieldAlignments[side]; }
    int GetOutfieldDepth(int side) const { return mOutfieldDepths[side]; }

    // The alignment that a choice stands for now.
    int ResolveInfieldAlignment(int alignment);
    int ResolveInfieldOverride(int alignment);
    int ResolveOutfieldAlignment(int alignment);
    int ResolveOutfieldDepth(int alignment, int depth);

private:
    // Gives all four infielders the same starting job before individual assignments.
    void SetAllInfieldJobs(int job);
    // Reads the job used when assigning coverage of the indicated base.
    int GetBaseCoverageJob(int base);
    // Clears computed and previous alignment choices for the next initialization.
    void ClearAlignments();

    void Reset(int allTeams);
    void ApplyStandardAlignments();
    // Works out what the automatic setting stands for, against the live batter.
    void ChooseDefaultAlignments();
    int ChooseInfieldAlignment();
    int ChooseInfieldOverride();
    int ChooseOutfieldAlignment();
    void SetDefaultAlignments(int allTeams);
    int GetMiddleCoverageFielder();
    int CalculateOutfieldDepth();
    int IsPowerHitter();
    int IsLightHitter();
    int ShouldUseExtremeShift();
    int ShouldUseSprayAlignment();
    int ShouldUsePullHitterAlignment();
    // Whether each of the situations calls for its own alignment.
    int ShouldPlayInfieldIn();
    int ShouldPlayOutfieldIn();
    int ShouldPlayForDoublePlay();
    int ShouldExpectBunt();
    int IsSlapHitter();
    int IsBaseHitBunter();
    int ShouldGuardLines();
    // Decides which infielders stay near their base, and which of them hold a runner.
    void AssignInfieldJobs();
    void AssignBaseCoverageJobs();
    void DetectAlignmentChanges();
    void ClearBaseCoverageJobs();
    void ResetCoverageOverride();
    void UpdateCoverageOverride();

    int mDefaultInfield;         // 0x0C value used for automatic alignment
    int mDefaultInfieldOverride; // 0x10 value used for automatic override
    int mInfieldJobs[4];         // 0x14 an eInfieldDuty for each of the positions 2..5
    int mDefaultOutfield;        // 0x24 value used for automatic alignment
    int mDefaultOutfieldDepth;   // 0x28 value used for automatic depth
    int mBaseCoverageJobs[3];    // 0x2C an eInfieldDuty for whoever covers each of the bases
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
