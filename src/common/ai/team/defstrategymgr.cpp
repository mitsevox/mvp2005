// Defense strategy choices. The file placement in ai_all is provisional. Its methods sit between
// the scene and defense substitution routines and supply the fielder's alignment choices.
#include "common/ai/team/defstrategymgr.h"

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

// Gives every infielder the same job before assigning individual bases to cover.
void cDefStrategyMgr::SetAllInfieldJobs(int job) {
    for (int position = 0; position < 4; ++position)
        mInfieldJobs[position] = job;
}

// The defensive assignment code uses this setting when it chooses who covers a base.
int cDefStrategyMgr::GetBaseCoverageJob(int base) {
    return mBaseCoverageJobs[base];
}
