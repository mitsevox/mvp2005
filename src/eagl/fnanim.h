#ifndef EAGL_FNANIM_H
#define EAGL_FNANIM_H

#pragma interface

#include "eagl/animtypeid.h"
#include "eagl/attributeblock.h"
#include "eagl/fnanimunkbase.h"

namespace EAGLAnim {

class AnimMemoryMap;
class BoneMask;
class EventHandler;
class MemoryPoolManager;
class PhaseChannel;
class PosePaletteBank;
class State;

// A point of the stride, as the phase track gives it: an angle from -180 to 180 degrees.
class PhaseValue {
public:
    PhaseValue() : mValue(0.0f) {}

    float mValue;
};

// The point of the stride that another animation should be entered at.
class MatchPhaseInput {
public:
    float mPhase;
    float mDirection; // Its sign says whether the phase should be growing or shrinking.
    float mMaxTime;   // How far to look, in frames. Zero or less looks at the whole cycle.
};

// A condition on the state of a state track.
class StateTest {
public:
    virtual bool Test(const State* state) const = 0;
};

// Playback interface used by the animation channel tables. In progress.
// The method order follows the second table at 0x806857C0.
class FnAnim : public FnAnimUnkBase {
    friend class MemoryPoolManager;

public:
    // Starts a player in memory that is already there, as EAGL's TAR class does.
    static void* operator new(unsigned int, void* place) { return place; }
    FnAnim() : mUnk04(0) {}
    virtual ~FnAnim() {}

    // A base channel has no sample components.
    virtual int GetDimension() const {
        return 0;
    }

    // Frame-rate changes are handled by channel types with their own timing.
    virtual void UseFPS(bool) {
    }

    // The base channel leaves the destination samples untouched.
    virtual void Eval(float, float, float*) {
    }

    // The base channel has no duration to report to the caller.
    virtual bool GetLength(float&) const {
        return false;
    }

    // Phase matching requires a channel that supplies phase data.
    virtual bool FindMatchTime(const MatchPhaseInput&, float&) const {
        return false;
    }

    // The base channel provides no scale, rotation or translation sample.
    virtual bool EvalSQT(float, float*, const BoneMask*) {
        return false;
    }

    // The base channel leaves the caller's phase value unchanged.
    virtual bool EvalPhase(float, PhaseValue&) {
        return false;
    }

    // Planar velocity is available only on channels that supply motion data.
    virtual bool EvalVel2D(float, float*) {
        return false;
    }

    // The base channel dispatches no animation events over the interval.
    virtual bool EvalEvent(float, float, EventHandler**, void*) {
        return false;
    }

    // The base channel leaves the single-time sample output untouched.
    virtual bool EvalAtTime(float, float*) {
        return false;
    }

    // The base channel supplies no keyed state sample.
    virtual bool EvalState(float, State*) {
        return false;
    }

    // The base channel leaves the palette pose output unchanged.
    virtual bool EvalPose(float, const PosePaletteBank*, float*) {
        return false;
    }

    // The base channel cannot supply a time for the requested state.
    virtual bool FindTime(const StateTest&, float, float&) {
        return false;
    }

    // A channel with no phase track has no phase map to expose.
    virtual PhaseChannel* GetPhaseChan() {
        return 0;
    }

    virtual const AttributeBlock* GetAttributeBlock();

    // The base player has no animated bone selection to report.
    virtual bool GetAnimatedBones(BoneMask*, int&, int&, int&) {
        return false;
    }

    // The base player contributes no bones to a shared selection.
    virtual bool GetAnimatedBonesAux(BoneMask*, int&, int&, int&) {
        return false;
    }

protected:
    // Reads a byte attribute of the player's map, when it has any.
    bool GetAttribute(AttributeId id, unsigned char& value) {
        const AttributeBlock* block = GetAttributeBlock();
        if (block == 0) {
            return false;
        }
        return block->GetAttribute(id, value);
    }

    unsigned int mUnk04; // Cleared by the mapped player constructor.
    AnimTypeId::Type mKind;
};

// The base channel provides no optional playback attributes.
inline const AttributeBlock* FnAnim::GetAttributeBlock() {
    return 0;
}

} // namespace EAGLAnim

#endif
