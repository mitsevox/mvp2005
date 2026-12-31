#include "eagl/anim/AttributeBlock.h"

namespace EAGLAnim {

// Finds the optional entry for this key in the sorted trailing table.
inline const AttributeBlock::Entry* AttributeBlock::FindAttribute(AttributeId id) const {
    unsigned int wanted = id;
    int low = 0;
    int high = mNumEntries - 1;
    while (low <= high) {
        int middle = (low + high) >> 1;
        unsigned int found = mEntries[middle].id;
        if (wanted > found) {
            low = middle + 1;
        } else if (wanted < found) {
            high = middle - 1;
        } else {
            return &mEntries[middle];
        }
    }
    return 0;
}

// Updates the caller's result only when the block contains the requested attribute.
bool AttributeBlock::GetAttribute(AttributeId id, void*& value) const {
    const Entry* entry = FindAttribute(id);
    if (entry == 0) {
        return false;
    }
    value = entry->value;
    return true;
}

} // namespace EAGLAnim
