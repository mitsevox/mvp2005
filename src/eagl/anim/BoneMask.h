#ifndef EAGL_ANIM_BONEMASK_H
#define EAGL_ANIM_BONEMASK_H

namespace EAGLAnim {

// Up to 256 bones, packed in eight 32-bit words.
class BoneMask {
public:
    explicit BoneMask(bool enabled = false);
    void SetAll(bool enabled);
    void SetBone(int bone, bool enabled);

    // Tests whether the bone is already in the mask.
    bool IsBoneSet(int bone) const {
        return (mBits[bone >> 5] & (1u << (bone & 31))) != 0;
    }

private:
    unsigned int mBits[8];
};

// The room that the masked calls of FnDeltaF3 and FnDeltaF1 have for the bones of their tracks.
// They don't check that a map stays below it.
enum { MAX_MASKED_TRACKS = 80 };

} // namespace EAGLAnim

#endif
