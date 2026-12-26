#include "eagl/modelinstance.h"
#include <string.h>

namespace EAGL {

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
    for (Model::VariableTable::iterator variable = table.begin(); variable != table.end();
         ++variable) {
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

// Gives the instances their own values for one variable, or their states or matrices. Answers
// whether the instance has something of that name.
bool ModelInstance::SetVariable(const char* name, const void* values, short unknown) {
    bool found = strcmp(name, "InstanceStates") == 0;
    if (found == true) {
        mStates = (const InstanceState*)values;
    } else {
        found = strcmp(name, "InstanceMatrices") == 0;
        if (found == true) {
            mMatrices = (const MATRIX4*)values;
        } else {
            for (int i = 0; i < mVariableCount; i++) {
                found = strcmp(name, mVariables[i].mName) == 0;
                if (found == true) {
                    mVariables[i].mValues = values;
                    mVariables[i].mUnk00 = unknown;
                    break;
                }
            }
        }
    }
    return found;
}

// Starts a fresh draw count before submitting the requested instance range.
bool ModelInstance::Draw(int first, int count) {
    mDrawCount = 0;
    mModel->DrawInstances(this, first, count);
    return true;
}

} // namespace EAGL
