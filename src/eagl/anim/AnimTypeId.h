#ifndef EAGL_ANIM_ANIMTYPEID_H
#define EAGL_ANIM_ANIMTYPEID_H

namespace EAGLAnim {

// The kind of a player and of the map it plays. The kinds without a map of their own are the
// ones that mix or change other players.
class AnimTypeId {
public:
    enum Type {
        RawPose = 0,
        RawEvent = 1,
        RawLinear = 2,
        Cycle = 3, // Repeats a stretch of another player.
        EventBlend = 4,
        Graft = 5,
        PoseBlend = 6,
        PoseMirror = 7,
        RunBlend = 8,
        TurnBlend = 9,
        DeltaLerp = 10,
        DeltaQuat = 11,
        KeyLerp = 12,
        KeyQuat = 13,
        Phase = 14,
        Compound = 15,
        RawState = 16,
        DeltaQuaternion = 17,
        DeltaFastQuaternion = 18,
        DeltaSingleQuaternion = 19,
        DeltaThreeComponent = 20,
        DeltaSingleComponent = 21,
        StatelessQuaternion = 22,
        StatelessThreeComponent = 23,
        CsisEvent = 24,
        PalettePose = 25
    };

    AnimTypeId(const unsigned short& id) : mId(id) {}
    AnimTypeId(const AnimTypeId& other) : mId(other.mId) {}
    operator Type() const { return (Type)mId; }

private:
    unsigned short mId;
};

} // namespace EAGLAnim

#endif
