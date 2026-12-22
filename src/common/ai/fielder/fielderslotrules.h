// fielderslotrules.h: which part of the field a defensive slot or a point belongs to. The names are
// ours.
#ifndef FIELDERSLOTRULES_H
#define FIELDERSLOTRULES_H

#include "realcore/realmath.h"

class cPlayer;

// Position tests used by the live play when it chooses defenders and covers bases. It holds no
// data: the live play inherits it, and other code makes one on the stack to ask a question.
class FielderSlotRules {
public:
    FielderSlotRules() {}
    virtual ~FielderSlotRules() {}

    int IsOutfieldSlot(int slot);
    bool IsOutsideOutfield(int slot);
    bool IsInfieldCoverageSlot(int base, int slot);
    bool IsInInfield(const COORD3& point);
    bool KeepNearMound(COORD3* point);
    bool IsHeadedFor(COORD3 from, COORD3 direction, COORD3 to, float* distance, float* cosine);
    // Returns a point from player and the two points (0x8020D028).
    COORD3 Unk8020D028(cPlayer* player, COORD3 from, COORD3 to);
};

#endif
