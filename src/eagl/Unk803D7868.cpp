#include "eagl/Unk803D7868.h"

namespace EAGL {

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

// Starts a fresh draw count before submitting the requested instance range.
bool ModelInstance::Draw(int first, int count) {
    mDrawCount = 0;
    mModel->DrawInstances(this, first, count);
    return true;
}

} // namespace EAGL
