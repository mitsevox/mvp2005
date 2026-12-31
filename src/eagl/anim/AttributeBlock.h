#ifndef EAGL_ANIM_ATTRIBUTEBLOCK_H
#define EAGL_ANIM_ATTRIBUTEBLOCK_H

namespace EAGLAnim {

// A key in the sorted animation attribute table. The target passes its 16-bit payload by address.
struct AttributeId {
    // The attributes known so far.
    enum {
        FramesPerSecond = 1
    };

    AttributeId(unsigned short id) : mId(id) {}
    AttributeId(const AttributeId& other) : mId(other.mId) {}
    operator unsigned int() const { return mId; }

private:
    unsigned short mId;
};

// Variable-sized animation metadata followed by a sorted array of entries.
class AttributeBlock {
public:
    bool GetAttribute(AttributeId id, void*& value) const;
    // A byte attribute is stored in the entry itself, in the first byte of its value word.
    bool GetAttribute(AttributeId id, unsigned char& value) const {
        void* data;
        if (GetAttribute(id, data)) {
            value = *(unsigned char*)&data;
            return true;
        }
        return false;
    }

private:
    struct Entry {
        AttributeId id;
        void* value;
    };

    const Entry* FindAttribute(AttributeId id) const;

    int mNumEntries;
    Entry mEntries[1];
};

} // namespace EAGLAnim

#endif
