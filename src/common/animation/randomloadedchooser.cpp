// EA's choosers/randomloadedchooser.cpp, anchored by the retail path in Choose at 0x8027985C.
// The class's primary bodies share the 0x80661F38 vtable. Its inline queries are at the end of
// animation_all, next to the other chooser queries.
#include "common/animation/randomloadedchooser.h"

// Set up an empty list for this tuning record.
cRandomLoaded::cRandomLoaded() : cChooser(sTypeId) {
}

// Expose the weighted list to the tuning parser.
void cRandomLoaded::Register() {
    AddParsable("a", "weights", &mWeights, 0);
}

// Release the weight list with its chooser.
cRandomLoaded::~cRandomLoaded() {
}

// Tunable instances use the main heap.
cTunables* cRandomLoaded::Create() {
    return new (gMainHeap) cRandomLoaded;
}
