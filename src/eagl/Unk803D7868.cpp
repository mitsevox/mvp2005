#include "eagl/Unk803D7868.h"
#include <string.h>

namespace EAGL {

// Whether two names are the same.
inline bool IsSameName(const char* a, const char* b) {
    return strcmp(a, b) == 0;
}

// Binds the instance to its model, with an empty override for each of the model's variables. Only
// the variables that may change get a place to copy an override to.
bool ModelInstance::Init(Model* model, unsigned int input) {
    mModel = model;
    mUnk04 = input;
    mStates = 0;
    const Model::VariableTable& table = model->GetVariableTable();
    mVariableCount = table.size();
    mVariables = (InstanceVariable*)EAGLInternal::EAGLMalloc(
        mVariableCount * sizeof(InstanceVariable), "[EAGL] InstanceVariable Array");
    int i = 0;
    for (const Model::Variable* variable = table.begin().mVariable;; ++variable) {
        if (variable == table.end().mVariable)
            break;
        const char* name = variable->mName;
        short size = variable->mSize;
        void* destination = variable->IsModifiable() ? variable->mValue : 0;
        const void* values = 0;
        mVariables[i].mUnk00 = 0;
        mVariables[i].mStride = size;
        mVariables[i].mName = name;
        mVariables[i].mValues = values;
        mVariables[i].mDestination = destination;
        i++;
    }
    return true;
}

// Starts an instance with no model or bound override arrays.
ModelInstance::ModelInstance()
    : mModel(0), mUnk04(0), mStates(0), mMatrices(0), mVariableCount(0), mVariables(0),
      mDrawCount(0), mUnk1C(10000) {}

// Returns the instance's variable array to the EAGL allocator.
ModelInstance::~ModelInstance() {
    if (mVariables != 0) {
        EAGLInternal::EAGLFree(mVariables, mVariableCount * sizeof(InstanceVariable));
    }
    mVariables = 0;
    mVariableCount = 0;
}

// Gives the instances their own values for one variable, or their states or matrices.
void ModelInstance::SetVariable(const char* name, const void* values, short unknown) {
    if (IsSameName(name, "InstanceStates") == true) {
        mStates = (const InstanceState*)values;
    } else if (IsSameName(name, "InstanceMatrices") == true) {
        mMatrices = (const MATRIX4*)values;
    } else {
        for (int i = 0; i < mVariableCount; i++) {
            if (IsSameName(name, mVariables[i].mName) == true) {
                mVariables[i].mValues = values;
                mVariables[i].mUnk00 = unknown;
                break;
            }
        }
    }
}

// Starts a fresh draw count before submitting the requested instance range.
bool ModelInstance::Draw(int first, int count) {
    mDrawCount = 0;
    mModel->DrawInstances(this, first, count);
    return true;
}

} // namespace EAGL
