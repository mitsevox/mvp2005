// offsubstitutionmgr.h: the batting team's half of the substitutions. The file and class names are
// ours, after EA's defsubstitutionmgr.cpp.
#ifndef OFFSUBSTITUTIONMGR_H
#define OFFSUBSTITUTIONMGR_H

#include "common/ai/team/substitutionmgr.h"

// Whether a pinch hitter or runner has to take over the position in the field as well.
enum eFieldingNeed {
    kFieldingRequired,
    kFieldingPreferred,
    kFieldingOptional // somebody else can come in to field, but it still counts for him
};

// The batting team's substitutions: pinch hitters and pinch runners.
class cOffSubstitutionMgr : public cSubstitutionMgr {
public:
    cOffSubstitutionMgr(cAIManager* manager, cTPScene* scene);
    virtual ~cOffSubstitutionMgr();

    void Init();
    void Restart();
    void CheckBattingOrderChange();
    void ResetForPlay();
    void PrepareForNextPitch();
    void FinishPlay();
    void ApplyBattingSideLineupChanges();
    // Whether the game asks for a better hitter than the pitcher whose turn is coming up.
    bool ShouldPinchHitForPitcher(cPlayer* pitcher);

private:
    // Whether the offense would have this player bunt.
    bool WouldBunt(cPlayer* player);
    void ConsiderPinchHitter();
    void CheckPitcherReplacementAtBat(cPlayer* player);
    void ConsiderLatePinchHitter(cPlayer* batter);
    // The selection is a mode of cSubstitutionCandidates::Choose.
    int TryOffensiveReplacement(cPlayer* player, int need, int selection);
    int PinchHit(cPlayer* batter, cPlayer* hitter, int need);
    cPlayer* ChoosePinchHitter(cPlayer* batter, int need, int selection, bool bunting);
    void ConsiderPinchRunners();
    int TryPinchRunner(cPlayer* runner, int need, int selection);
    int PinchRun(cPlayer* runner, cPlayer* replacement, int need);
    cPlayer* ChoosePinchRunner(cPlayer* runner, int need, int selection);
    int GetOffensiveReplacementReason(cPlayer* player);
    bool CanCheckOffensiveSubstitutions();
    void ClearLineupPositions();
    int GetLineupPosition(int side);
    void SetLineupPosition(int side, int position);

    int mLineupPositions[2];  // 0x5C last observed position for each side, or 0xFF
};

#endif
