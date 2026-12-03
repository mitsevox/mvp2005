#ifndef EAGL_MODEL_H
#define EAGL_MODEL_H

#include "eagl/base.h"
#include "realcore/realmath.h"

struct SHAPE;

namespace EAGLUtil { class SphereMapManager; }

namespace EAGL {
class DrawArray;
class DynamicLoader;
class TAR;
struct GeoPrim;
struct Variation;
} // namespace EAGL

namespace EAGLInternal {
class BitField;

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
    // View of the textures assigned to a resource name.
    // In progress: the five-word layout follows texture lookup and replacement.
    struct TARList {
        const char* mName;
        int mCount;
        int mOffset;
        TAR** mTextures;
        const EAGLInternal::BitField* mOffsets;
    };

    // In progress: the recovered searches use records with a sixteen-byte stride.
    struct Variable {
        const char* mName;
        char mPad04[2]; // The field before the variable flags.
        unsigned short mFlags;
        char mPad08[8]; // The value and its other metadata are in the remaining bytes.

        bool IsModifiable() const;
    };

    // A name-indexed list of model variables (library map and target layout).
    class VariableTable {
    public:
        // A position in the table, including its one-past-end position.
        struct iterator {
            const Variable* mVariable;

            // Marks a record or the end of its table.
            iterator(const Variable* variable) : mVariable(variable) {}
        };

        iterator find_first(const char* prefix) const;
        iterator find_end(const char* prefix) const;

    private:
        // One past the last record in this table.
        iterator end() const { return iterator(mCount + mVariables); }

        const Variable* mVariables;
        int mCount;
    };

    static VerbosityControl sVerbosityControl;

    TARList GetTARList(const char* name) const;
    void SetTexture(const TARList& textures, SHAPE* shape);
    void SetTexture(const char* name, SHAPE* shape);
    void Draw(MATRIX4& matrix);
    void Optimize();
    void Patch(Variation* variation);
    void CheckIfSafeToDelete();

    int GetGroupCount() const { return mGroupCount; }

private:
    friend void EAGLInternal::ModelConstructor(void*, EAGL::DynamicLoader*, const char*);

    friend class EAGLUtil::SphereMapManager;

    VariableTable mVariableTable;
    char mPad08[4]; // The unknown word after the variable table.
    MATRIX4 mMatrix;
    char mPad4C[0x50]; // State preceding the visibility group count.
    int mGroupCount;
    char mPadA0[0x2C]; // Other data preceding the geometry stream.
    const int* mGeometry;
    char mPadD0[0xC]; // State between geometry and the last draw frame.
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
