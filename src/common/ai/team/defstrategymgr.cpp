// Defense strategy choices. The file placement in ai_all is provisional. Its methods sit between
// the scene and defense substitution routines and supply the fielder's alignment choices.
#include "common/ai/team/defstrategymgr.h"

#include "common/ai/player/player.h"
#include "common/ai/scenes/scene.h"

extern "C" int lbl_80620388;          // debug defensive-strategy switch
extern "C" unsigned int lbl_8062038C; // forced infield alignment
extern "C" unsigned int lbl_80620390; // forced infield override
extern "C" unsigned int lbl_806203A4; // forced outfield alignment
extern "C" unsigned int lbl_806203A8; // forced outfield depth

// Convert the four infield positions to job indices, defaulting to index zero.
unsigned int GetInfieldJobIndex(unsigned int position) {
    unsigned int index = position - 2;
    if (index <= 3)
        return index;
    return 0;
}

// Initializes the defensive choices before the teams take the field.
cDefStrategyMgr::cDefStrategyMgr(cAIManager* manager, cTPScene* scene)
    : cTeamAI(manager, scene) {
    Init();
}

// The strategy holds only settings for its teams.
cDefStrategyMgr::~cDefStrategyMgr() {}

// Establishes default defensive choices for both clubs at game setup.
void cDefStrategyMgr::Init() {
    Reset(1);
}

// Restores the four standard alignment choices for both sides.
void cDefStrategyMgr::EnterGame() {
    ApplyStandardAlignments();
}

// Starts the strategy again with the same defaults as a new game.
void cDefStrategyMgr::Restart() {
    Init();
}

// Starts a play with defaults for the currently automated teams.
void cDefStrategyMgr::ResetForPlay() {
    Reset(0);
}

// Removes any coverage mode or base selection left by the previous play.
void cDefStrategyMgr::ClearCoverageOverrideForPlay() {
    ResetCoverageOverride();
}

// Clears the computed strategy and jobs for the next defensive play.
void cDefStrategyMgr::ResetForDefensivePlay() {
    Reset(0);
}

// Recomputes both teams' alignment choices when the live setup changes.
void cDefStrategyMgr::RefreshDefaultAlignments() {
    SetDefaultAlignments(1);
}

// Applies changes to coverage after the alignment change has been considered.
void cDefStrategyMgr::UpdateForPlay() {
    DetectAlignmentChanges();
    UpdateCoverageOverride();
}

// Selects the fielding team's infield alignment, unless debug settings force a choice.
int cDefStrategyMgr::GetInfieldAlignment() {
    if (lbl_80620388 == 1 && lbl_8062038C > 1)
        return lbl_8062038C;
    int side = mScene->mBackend->mGame.mState->mState.mBattingSide == 0;
    return ResolveInfieldAlignment(mInfieldAlignments[side]);
}

// Selects the fielding team's infield override for the current play.
int cDefStrategyMgr::GetInfieldOverride() {
    if (lbl_80620388 == 1 && lbl_80620390 > 1)
        return lbl_80620390;
    int side = mScene->mBackend->mGame.mState->mState.mBattingSide == 0;
    return ResolveInfieldOverride(mInfieldOverrides[side]);
}

// Selects the fielding team's outfield alignment, including an explicit debug choice.
int cDefStrategyMgr::GetOutfieldAlignment() {
    if (lbl_80620388 == 1 && lbl_806203A4 > 1)
        return lbl_806203A4;
    int side = mScene->mBackend->mGame.mState->mState.mBattingSide == 0;
    return ResolveOutfieldAlignment(mOutfieldAlignments[side]);
}

// Resolves the fielding team's outfield depth using its effective alignment.
int cDefStrategyMgr::GetOutfieldDepth() {
    if (lbl_80620388 == 1 && lbl_806203A8 > 1)
        return lbl_806203A8;
    int side = mScene->mBackend->mGame.mState->mState.mBattingSide == 0;
    int alignment = GetOutfieldAlignment();
    return ResolveOutfieldDepth(alignment, mOutfieldDepths[side]);
}

// Leaves the chosen alignment in place unless the team uses the automatic setting.
int cDefStrategyMgr::ResolveInfieldAlignment(int alignment) {
    if (alignment == 1)
        return mDefaultInfield;
    return alignment;
}

// An automatic override follows the current defensive situation.
int cDefStrategyMgr::ResolveInfieldOverride(int alignment) {
    if (alignment == 1)
        return mDefaultInfieldOverride;
    return alignment;
}

// An automatic outfield alignment follows the current defensive situation.
int cDefStrategyMgr::ResolveOutfieldAlignment(int alignment) {
    if (alignment == 1)
        return mDefaultOutfield;
    return alignment;
}

// Alignment 11 fixes the depth at setting 2, even when the team picked another depth.
int cDefStrategyMgr::ResolveOutfieldDepth(int alignment, int depth) {
    if (alignment != 11) {
        if (depth == 1)
            return mDefaultOutfieldDepth;
        return depth;
    }
    return 2;
}

// Records the team's alignment choice for the next play in the field.
void cDefStrategyMgr::SetInfieldAlignment(int side, int alignment) {
    mInfieldAlignments[side] = alignment;
}

// Records the team's override separately from its ordinary alignment.
void cDefStrategyMgr::SetInfieldOverride(int side, int alignment) {
    mInfieldOverrides[side] = alignment;
}

// Records the team's outfield alignment independently of the infield.
void cDefStrategyMgr::SetOutfieldAlignment(int side, int alignment) {
    mOutfieldAlignments[side] = alignment;
}

// Records the team's depth preference for later use with its alignment.
void cDefStrategyMgr::SetOutfieldDepth(int side, int depth) {
    mOutfieldDepths[side] = depth;
}

// Holds the fielder's requested base until the next coverage update.
void cDefStrategyMgr::SetCoverageOverride(int enabled, int base) {
    mCoverageOverride = enabled;
    mOverrideBase = base;
}

// Timestamps a new request before the coverage update can apply it.
void cDefStrategyMgr::SetCoverageMode(int mode) {
    if (mRequestedCoverageMode != mode) {
        mRequestedCoverageMode = mode;
        mCoverageModeTime = mScene->mFrameCount * (1.0f / 60.0f);
    }
}

// Supplies the field-position slot assigned to cover the requested base.
int cDefStrategyMgr::GetCoverageFielder(int base) {
    int position = 0;
    switch (base) {
    case 0: position = 2; break;
    case 1: position = GetMiddleCoverageFielder(); break;
    case 2: position = 4; break;
    case 3: position = 1; break;
    }
    return position;
}

// Returns a coverage index only for positions assigned to a base.
int cDefStrategyMgr::GetCoverageJobIndex(int position) {
    int base = -1;
    switch (position) {
    case 1: base = 3; break;
    case 2: base = 0; break;
    case 3:
    case 5:
        if (GetMiddleCoverageFielder() == position)
            base = 1;
        break;
    case 4: base = 2; break;
    }
    return base;
}

// Refreshes team alignment defaults and clears any active defensive assignments.
void cDefStrategyMgr::Reset(int allTeams) {
    SetDefaultAlignments(allTeams);
    ClearAlignments();
    ClearBaseCoverageJobs();
    SetAllInfieldJobs(0);
    ResetCoverageOverride();
}

// Starts both sides in the regular infield and outfield setup.
void cDefStrategyMgr::ApplyStandardAlignments() {
    for (int side = 0; side < 2; ++side) {
        mInfieldAlignments[side] = 2;
        mOutfieldAlignments[side] = 2;
        mInfieldOverrides[side] = 2;
        mOutfieldDepths[side] = 2;
    }
}

// Starts the next strategy with neither computed choices nor previous choices.
void cDefStrategyMgr::ClearAlignments() {
    mDefaultInfield = 0;
    mDefaultInfieldOverride = 0;
    mDefaultOutfield = 0;
    mDefaultOutfieldDepth = 0;
    mPreviousInfield = 0;
    mPreviousInfieldOverride = 0;
    mPreviousOutfield = 0;
    mPreviousOutfieldDepth = 0;
}

// Choose a depth adjustment only when the batter's value reaches one of its thresholds.
int cDefStrategyMgr::CalculateOutfieldDepth() {
    int depth = 2;
    if (IsBatterAdjustmentHigh() == 1)
        depth = 3;
    if (depth == 2 && IsBatterAdjustmentLow() == 1)
        depth = 4;
    return depth;
}

// Automatic strategy leaves the extreme shift disabled.
int cDefStrategyMgr::ShouldUseExtremeShift() {
    return 0;
}

// Automatic strategy leaves the explicit spray alignment disabled.
int cDefStrategyMgr::ShouldUseSprayAlignment() {
    return 0;
}

// Automatic strategy leaves the pull-hitter alignment disabled.
int cDefStrategyMgr::ShouldUsePullHitterAlignment() {
    return 0;
}

// Compare the live batter's adjustment with the high threshold for outfield depth.
int cDefStrategyMgr::IsBatterAdjustmentHigh() {
    cPlayer* batter = GetOpposingBatter(2);
    return batter->mBattingRatings.GetPower(batter->mPitcherHand, batter->mScene, batter->mInt708, 1) >= 0.9f;
}

// Compare the live batter's adjustment with the low threshold for outfield depth.
int cDefStrategyMgr::IsBatterAdjustmentLow() {
    cPlayer* batter = GetOpposingBatter(2);
    return batter->mBattingRatings.GetPower(batter->mPitcherHand, batter->mScene, batter->mInt708, 1) <= 0.35f;
}

// Gives every infielder the same job before assigning individual bases to cover.
void cDefStrategyMgr::SetAllInfieldJobs(int job) {
    for (int position = 0; position < 4; ++position)
        mInfieldJobs[position] = job;
}

// Clears the coverage job for each of the three bases.
void cDefStrategyMgr::ClearBaseCoverageJobs() {
    for (int base = 0; base < 3; ++base)
        mBaseCoverageJobs[base] = 0;
}

// The defensive assignment code uses this setting when it chooses who covers a base.
int cDefStrategyMgr::GetBaseCoverageJob(int base) {
    return mBaseCoverageJobs[base];
}

// Restores the coverage state before any override or mode request.
void cDefStrategyMgr::ResetCoverageOverride() {
    mRequestedCoverageMode = 0;
    mCoverageBase = -1;
    mCoverageModeTime = 0.0f;
    mCoverageMode = 0;
    mCoverageOverride = 0;
    mOverrideBase = -1;
}

// A manual base selection takes effect immediately. Other changes wait a fifth of a second.
void cDefStrategyMgr::UpdateCoverageOverride() {
    const float delay = 0.2f;
    float time = mScene->mFrameCount * (1.0f / 60.0f);
    if (mCoverageOverride == 1) {
        mCoverageMode = mCoverageOverride;
        mCoverageBase = mOverrideBase;
    } else {
        if (mCoverageMode != mRequestedCoverageMode && time > mCoverageModeTime + delay)
            mCoverageMode = mRequestedCoverageMode;
        mCoverageBase = -1;
    }
}
