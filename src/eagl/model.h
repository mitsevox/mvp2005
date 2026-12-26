#ifndef EAGL_MODEL_H
#define EAGL_MODEL_H

#include "eagl/base.h"
#include "eagl/bitfield.h"
#include "eagl/tar.h"
#include "realcore/realmath.h"

struct SHAPE;

namespace EAGLUtil { class SphereMapManager; }

namespace EAGL {
class DrawArray;
class DynamicLoader;
class ModelInstance;
struct GeoPrim;
struct Variation;
} // namespace EAGL

namespace EAGLInternal {
// Index used by model command streams to resolve per-variation data.
extern int CurrentVariation;

void ModelConstructor(void* object, EAGL::DynamicLoader* loader, const char* name);
void ModelDestructor(void* object);
} // namespace EAGLInternal

namespace EAGL {

// A loaded model and its rendering resources (library map and target layout).
// In progress: only members used by the recovered methods are declared.
class Model {
public:
    // One named image of the model, with every texture that shows it.
    struct ModelShape {
        struct TAR_iterator;

        const char* mName;
        int mCount;
        int mOffset; // From a texture's first copy to the current variation's copy.
        const char** mTextures;
        const EAGLInternal::BitField* mOffsets; // Which textures have a copy per variation.

        ModelShape() {}
        ModelShape(const char* name, int count, int offset, const char** textures,
                   const EAGLInternal::BitField* offsets)
            : mName(name), mCount(count), mOffset(offset), mTextures(textures),
              mOffsets(offsets) {}

        TAR_iterator TAR_begin() const {
            return TAR_iterator(mTextures, 0, mCount, mOffset, mOffsets);
        }
        TAR_iterator TAR_end() const {
            return TAR_iterator(mTextures, mCount, mCount, mOffset, mOffsets);
        }

        // Steps through the textures as the current variation sees them.
        struct TAR_iterator {
            const char** mTextures;
            int mIndex;
            int mCount;
            int mOffset;
            const EAGLInternal::BitField* mOffsets;

            TAR_iterator(const char** textures, int index, int count, int offset,
                         const EAGLInternal::BitField* offsets)
                : mTextures(textures), mIndex(index), mCount(count), mOffset(offset),
                  mOffsets(offsets) {}

            // A texture without variations uses its only copy.
            int GetOffset() const {
                if (mOffsets->GetBit(mIndex))
                    return mOffset;
                return 0;
            }

            TAR* operator*() const { return (TAR*)(mTextures[mIndex] + GetOffset()); }

            // The current texture, or the array itself as the end marker.
            TAR* Get() const {
                if (mIndex >= mCount)
                    return (TAR*)mTextures;
                return **this;
            }

            TAR_iterator& operator++() {
                ++mIndex;
                return *this;
            }
            bool operator!=(const TAR_iterator& other) const { return Get() != other.Get(); }
        };
    };

    // The textures that show the image with a given name.
    struct TARList : public ModelShape {
        TARList(const ModelShape& shape) : ModelShape(shape) {}
    };

    // One of the model's render variables, such as a light or a colour.
    struct Variable {
        const char* mName;
        short mSize; // Of one value, in bytes.
        unsigned short mFlags;
        int mCount; // How many values there are.
        void* mValue;

        bool IsModifiable() const;
        // Fails, with 0 as the value, when the variable is not modifiable.
        bool GetModifiableValue(void*& value) const {
            if (IsModifiable()) {
                value = mValue;
                return true;
            }
            value = 0;
            return false;
        }
        // The same with the number of values.
        bool GetModifiableValue(void*& value, int& count) const {
            if (IsModifiable()) {
                value = mValue;
                count = mCount;
                return true;
            }
            value = 0;
            count = 0;
            return false;
        }
        // Copies as many values as the variable has, so there must be that many.
        template <class T> void SetValues(const T* values) const {
            for (int i = 0; i < mCount; ++i)
                ((T*)mValue)[i] = values[i];
        }
    };

    // A name-indexed list of model variables (library map and target layout).
    class VariableTable {
    public:
        // A position in the table, including its one-past-end position.
        struct iterator {
            const Variable* mVariable;

            // Marks a record or the end of its table.
            iterator(const Variable* variable) : mVariable(variable) {}

            const Variable* operator->() const { return mVariable; }
            iterator& operator++() {
                ++mVariable;
                return *this;
            }
            iterator& operator--() {
                --mVariable;
                return *this;
            }
            bool operator==(const iterator& other) const { return mVariable == other.mVariable; }
            bool operator!=(const iterator& other) const { return !(*this == other); }
        };

        iterator find_first(const char* prefix) const;
        iterator find_end(const char* prefix) const;
        iterator begin() const { return iterator(mVariables); }
        // One past the last record in this table.
        iterator end() const { return iterator(mCount + mVariables); }
        int size() const { return mCount; }

    private:
        friend class Model;

        const Variable* mVariables;
        int mCount;
    };

    // Steps through all of the model's variables.
    struct Variable_iterator {
        const Variable* mVariable;

        Variable_iterator(const Variable* variable) : mVariable(variable) {}
    };

    Variable_iterator Variable_begin() const { return Variable_iterator(mVariableTable.mVariables); }
    Variable_iterator Variable_end() const {
        return Variable_iterator(mVariableTable.mCount + mVariableTable.mVariables);
    }

    struct ModelShape_iterator;

    // The packed list starts at the first image name and stops at a null name.
    ModelShape_iterator ModelShape_begin() const {
        return ModelShape_iterator(mShapes, mVariation);
    }
    ModelShape_iterator ModelShape_end() const {
        const int* list = mShapes;
        const char* name = (const char*)*list;
        while (name != 0) {
            ++list;
            int count = *list++;
            list += count;
            list += (((const EAGLInternal::BitField*)list)->GetMemoryImageSize() + 3) / 4;
            name = (const char*)*list;
        }
        return ModelShape_iterator(list, mVariation);
    }

    // Steps through the model's packed list of images. Each entry holds a name, a count, that many
    // texture pointers and a bit per texture, padded to a whole word.
    struct ModelShape_iterator {
        const int* mList;
        int mOffset;

        ModelShape_iterator(const int* list, int variation)
            : mList(list), mOffset(variation * sizeof(EAGLInternal::RuntimeTARSlot)) {}

        ModelShape operator*() const {
            ModelShape shape;
            shape.mName = (const char*)mList[0];
            shape.mCount = mList[1];
            shape.mOffset = mOffset;
            shape.mTextures = (const char**)(mList + 2);
            shape.mOffsets = (const EAGLInternal::BitField*)(shape.mTextures + shape.mCount);
            return shape;
        }
        ModelShape_iterator& operator++() {
            ++mList;
            int count = *mList++;
            mList += count;
            mList += (((const EAGLInternal::BitField*)mList)->GetMemoryImageSize() + 3) / 4;
            return *this;
        }
        bool operator!=(const ModelShape_iterator& other) const { return mList != other.mList; }
    };

    static VerbosityControl sVerbosityControl;

    TARList GetTARList(const char* name) const;
    void SetTextures(const char* shapes);
    void SetTexture(const TARList& textures, SHAPE* shape);
    void SetTexture(const char* name, SHAPE* shape);
    void Draw(MATRIX4& matrix);
    void DrawInstances(ModelInstance* instance, int first, int count);
    void Optimize();
    void Patch(Variation* variation);
    void CheckIfSafeToDelete();

    // One group of the model's primitives: whether it is drawn, and where its bounding box is, in words
    // from the group.
    struct Group {
        unsigned short mBoundsOffset;
        unsigned short mIsVisible;

        void GetBounds(COORD3& min, COORD3& max) const
        {
            COORD4 low = ((const COORD4*)((const int*)this + mBoundsOffset))[0];
            COORD4 high = ((const COORD4*)((const int*)this + mBoundsOffset))[1];
            min.x = low.x;
            min.y = low.y;
            min.z = low.z;
            max.x = high.x;
            max.y = high.y;
            max.z = high.z;
        }
    };

    int GetGroupCount() const { return mGroupCount; }
    // The group with a number and its name, or 0 when the model has no such group.
    Group* GetGroup(int group) const
    {
        if (group < mGroupCount)
            return &mGroups[group + 1];
        return 0;
    }
    const char* GetGroupName(int group) const
    {
        return group >= 0 && group < mGroupCount ? mGroupNames[group] : 0;
    }
    const VariableTable& GetVariableTable() const { return mVariableTable; }

private:
    friend void EAGLInternal::ModelConstructor(void*, EAGL::DynamicLoader*, const char*);

    friend class EAGLUtil::SphereMapManager;

    bool IsGroupVisible(int group) const { return mGroups[group + 1].mIsVisible != 0; }
    void DrawGeometry();

    VariableTable mVariableTable;
    char mPad08[4]; // The unknown word after the variable table.
    MATRIX4 mMatrix;
    char mPad4C[0x40]; // The space between the transform and the bounding sphere.
    COORD4 mBoundingSphere; // The radius is in w.
    int mGroupCount;
    const char* const* mGroupNames;
    Model* mSharedChildren; // Drawn with this model's transform.
    Model* mWorldChildren;  // Drawn with their own transforms.
    Model* mLocalChildren;  // Drawn with their own transforms relative to this model.
    Model* mNext;           // The next model in the same child list.
    char mPadB4[8];         // The words before the list of images.
    const int* mShapes;
    int mVariation;
    Group* mGroups; // The first entry is reserved.
    int mPrimitiveCount;
    const int* mGeometry;
    Variation* mPatches; // Applied before each draw.
    char mPadD4[8];      // State between the patches and the last draw frame.
    unsigned int mLastDrawFrame;
};

// Changes the model's references to bind a particular variation.
// In progress: the layout follows the counted address/value records read by Patch.
struct Variation {
    int mCount;
    unsigned int mPatches[1]; // Address/value pairs follow the header in the same block.
};

// A model built from primitives at runtime (library map and target layout).
// In progress: the offset 0x40 word and the trailing allocation word are unresolved.
class DynamicModel {
public:
    DynamicModel();
    ~DynamicModel();

    static void* operator new(unsigned int size) {
        return EAGLInternal::EAGLMalloc(size, 0);
    }

    static void operator delete(void* object, unsigned int size) {
        EAGLInternal::EAGLFree(object, size);
    }

    int AddGeoPrim(GeoPrim* prim);
    void Draw();

    void SetModelMatrix(MATRIX4& matrix);

private:
    MATRIX4 mMatrix;
    int mUnk40;
    int mCapacity;
    int mCount;
    GeoPrim** mGeoPrims;
    DrawArray** mDrawArrays;
    char mPad54[4]; // Trailing allocation bytes unused by the recovered methods.
};

} // namespace EAGL

#endif
