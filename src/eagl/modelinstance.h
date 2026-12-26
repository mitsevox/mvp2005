#ifndef EAGL_UNK803D7868_H
#define EAGL_UNK803D7868_H

#include "eagl/model.h"

namespace EAGL {

// A model and the per-instance inputs it uses during a batched draw.
// In progress: the context word and the trailing default are still unnamed.
class ModelInstance {
public:
    ModelInstance();
    ~ModelInstance();
    bool Init(Model* model, unsigned int input);
    bool SetVariable(const char* name, const void* values, short unknown);
    bool Draw(int first, int count);

    static void* operator new(unsigned int size) { return EAGLInternal::EAGLMalloc(size, 0); }
    static void operator delete(void* instance, unsigned int size) {
        EAGLInternal::EAGLFree(instance, size);
    }

private:
    friend class Model;

    // Whether one copy is drawn, and with which texture variation.
    struct InstanceState {
        int mIsVisible;
        short mVariation;
    };

    // One name-indexed array override for the instance's model.
    struct InstanceVariable {
        short mUnk00; // SetVariable's last argument; its use is unknown.
        short mStride;
        const void* mValues;
        void* mDestination;
        const char* mName;
    };

    Model* mModel;
    unsigned int mUnk04; // Additional input cached by the instance setup.
    const InstanceState* mStates;
    const MATRIX4* mMatrices;
    int mVariableCount;
    InstanceVariable* mVariables;
    int mDrawCount;
    int mUnk1C; // Initialized to 10000; its consumer is unresolved.
};

} // namespace EAGL

#endif
