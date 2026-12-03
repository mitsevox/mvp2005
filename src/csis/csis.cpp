// The FIFA 2005 and UEFA maps place these interfaces in libcsisgcz.a(csis.o).
// The first Set wrapper's ownership remains provisional.
#include "csis_internal.h"

#include <string.h>

#include "realcore/realsystem/osmutex.h"

extern OSMutex lbl_806AA8A4;
extern Csis::RegistryLink* lbl_806AA89C;
extern EA::Allocator::IAllocator* lbl_806AA8A0;
extern int lbl_80626DC0;
extern unsigned short lbl_80626DC4;

namespace Csis {

// Resolves a function handle under the interface lock.
Result FunctionHandle::Set(const InterfaceId* pInterfaceId)
{
    System::Lock();
    Result result = SetFast(pInterfaceId);
    System::Unlock();
    return result;
}

// Resolves a named function in the registered interface tables.
Result FunctionHandle::SetFast(const InterfaceId* pInterfaceId)
{
    bool matchAnySystem = false;
    for (;;) {
        RegistryLink* pLink = lbl_806AA89C;
        while (pLink) {
            Registry* pRegistry = RegistryFromLink(pLink);
            FunctionEntry* pTable = pRegistry->pFunctions;
            int count = pRegistry->numFunctions;
            if (pRegistry->systemCrc == pInterfaceId->systemCrc || matchAnySystem) {
                for (int i = 0; i < count; ++i) {
                    FunctionEntry* pEntry = &pTable[i];
                    if (pInterfaceId->interfaceCrc == pEntry->key.parts.crc &&
                        strcmp(pInterfaceId->pString, pEntry->name.pString) == 0) {
                        mpPrivate = pEntry;
                        mKey = pEntry->key.value;
                        return RESULT_OK;
                    }
                }
            }
            pLink = pRegistry->link.pNext;
        }
        if (matchAnySystem)
            break;
        matchAnySystem = true;
    }
    return RESULT_ERR_NOTFOUND;
}

// Checks whether the stored key still belongs to the published function.
Result FunctionHandle::Valid()
{
    if (mKey < 0)
        return (Result)mKey;
    if (!mpPrivate)
        return RESULT_ERR_UNINITIALIZED;
    if (mKey == ((FunctionEntry*)mpPrivate)->key.value)
        return RESULT_OK;
    mKey = RESULT_ERR_HANDLEEXPIRED;
    mpPrivate = 0;
    return RESULT_ERR_HANDLEEXPIRED;
}

// New class handles cannot construct instances before they are bound.
ClassHandle::ClassHandle() : mKey(RESULT_ERR_HANDLEEXPIRED)
{
}

// Resolves a class handle under the interface lock.
Result ClassHandle::Set(const InterfaceId* pInterfaceId)
{
    System::Lock();
    Result result = SetFast(pInterfaceId);
    System::Unlock();
    return result;
}

// Resolves a named class in the registered interface tables.
Result ClassHandle::SetFast(const InterfaceId* pInterfaceId)
{
    bool matchAnySystem = false;
    for (;;) {
        RegistryLink* pLink = lbl_806AA89C;
        while (pLink) {
            Registry* pRegistry = RegistryFromLink(pLink);
            ClassEntry* pTable = pRegistry->pClasses;
            int count = pRegistry->numClasses;
            if (pRegistry->systemCrc == pInterfaceId->systemCrc || matchAnySystem) {
                for (int i = 0; i < count; ++i) {
                    ClassEntry* pEntry = &pTable[i];
                    if (pInterfaceId->interfaceCrc == pEntry->key.parts.crc &&
                        strcmp(pInterfaceId->pString, pEntry->name.pString) == 0) {
                        mpPrivate = pEntry;
                        mKey = pEntry->key.value;
                        return RESULT_OK;
                    }
                }
            }
            pLink = pRegistry->link.pNext;
        }
        if (matchAnySystem)
            break;
        matchAnySystem = true;
    }
    return RESULT_ERR_NOTFOUND;
}

// Checks whether the stored key still belongs to the published class.
Result ClassHandle::Valid()
{
    if (mKey < 0)
        return (Result)mKey;
    if (!mpPrivate)
        return RESULT_ERR_UNINITIALIZED;
    if (mKey == ((ClassEntry*)mpPrivate)->key.value)
        return RESULT_OK;
    mKey = RESULT_ERR_HANDLEEXPIRED;
    mpPrivate = 0;
    return RESULT_ERR_HANDLEEXPIRED;
}

// New variable handles cannot publish changes before they are bound.
GlobalVariableHandle::GlobalVariableHandle() : mKey(RESULT_ERR_HANDLEEXPIRED)
{
}

// Resolves a variable handle under the interface lock.
Result GlobalVariableHandle::Set(const InterfaceId* pInterfaceId)
{
    System::Lock();
    Result result = SetFast(pInterfaceId);
    System::Unlock();
    return result;
}

// Resolves a named variable in the registered interface tables.
Result GlobalVariableHandle::SetFast(const InterfaceId* pInterfaceId)
{
    bool matchAnySystem = false;
    for (;;) {
        RegistryLink* pLink = lbl_806AA89C;
        while (pLink) {
            Registry* pRegistry = RegistryFromLink(pLink);
            VariableEntry* pTable = pRegistry->pVariables;
            int count = pRegistry->numVariables;
            if (pRegistry->systemCrc == pInterfaceId->systemCrc || matchAnySystem) {
                for (int i = 0; i < count; ++i) {
                    VariableEntry* pEntry = &pTable[i];
                    if (pInterfaceId->interfaceCrc == pEntry->key.parts.crc &&
                        strcmp(pInterfaceId->pString, pEntry->name.pString) == 0) {
                        mpPrivate = pEntry;
                        mKey = pEntry->key.value;
                        return RESULT_OK;
                    }
                }
            }
            pLink = pRegistry->link.pNext;
        }
        if (matchAnySystem)
            break;
        matchAnySystem = true;
    }
    return RESULT_ERR_NOTFOUND;
}

// Checks whether the stored key still belongs to the published variable.
Result GlobalVariableHandle::Valid()
{
    if (mKey < 0)
        return (Result)mKey;
    if (!mpPrivate)
        return RESULT_ERR_UNINITIALIZED;
    if (mKey == ((VariableEntry*)mpPrivate)->key.value)
        return RESULT_OK;
    mKey = RESULT_ERR_HANDLEEXPIRED;
    mpPrivate = 0;
    return RESULT_ERR_HANDLEEXPIRED;
}

// Delivers a class instance's parameters to its member-data subscribers.
void ClassData::SendParameters(Parameter* pParameters)
{
    for (MemberDataClient* pClient = pMemberClients; pClient; pClient = pClient->pNext)
        pClient->pClientFunc(pParameters, pClient->pClientData);
}

// Installs the allocator used by CSIS instances.
Result System::SetAllocator(EA::Allocator::IAllocator* pAllocator)
{
    lbl_806AA8A0 = pAllocator;
    return RESULT_OK;
}

// Reports the installed allocator; a null pointer means initialization is incomplete.
Result System::GetAllocator(EA::Allocator::IAllocator** ppAllocator)
{
    *ppAllocator = lbl_806AA8A0;
    if (!lbl_806AA8A0)
        return RESULT_ERR_UNINITIALIZED;
    return RESULT_OK;
}

// Starts an empty interface registry and initializes its mutex.
Result System::Init()
{
    OSInitMutex(&lbl_806AA8A4);
    lbl_806AA89C = 0;
    lbl_80626DC0 = 1;
    return RESULT_OK;
}

// Clears the system's initialized state.
Result System::Restore()
{
    lbl_80626DC0 = 0;
    return RESULT_OK;
}

// Takes the registry mutex before touching published interfaces or callbacks.
Result System::Lock()
{
    OSLockMutex(&lbl_806AA8A4);
    return RESULT_OK;
}

// Releases the registry mutex after updating or dispatching an interface.
Result System::Unlock()
{
    OSUnlockMutex(&lbl_806AA8A4);
    return RESULT_OK;
}

// Publishes a block of serialized interface tables and assigns fresh handle keys.
Result System::Subscribe(void* pInterface)
{
    Registry* pRegistry = (Registry*)pInterface;
    char* pBlob = (char*)pInterface;
    pRegistry->pFunctions = (FunctionEntry*)(pRegistry + 1);
    pRegistry->pClasses = (ClassEntry*)(pRegistry->pFunctions + pRegistry->numFunctions);
    pRegistry->pVariables = (VariableEntry*)(pRegistry->pClasses + pRegistry->numClasses);

    for (int i = 0; i < pRegistry->numFunctions; ++i) {
        pRegistry->pFunctions[i].name.pString = pBlob + pRegistry->pFunctions[i].name.offset;
        ++lbl_80626DC4;
        if (lbl_80626DC4 >= 0x8000)
            lbl_80626DC4 = 1;
        pRegistry->pFunctions[i].key.parts.generation = lbl_80626DC4;
    }
    for (int i = 0; i < pRegistry->numClasses; ++i) {
        pRegistry->pClasses[i].name.pString = pBlob + pRegistry->pClasses[i].name.offset;
        ++lbl_80626DC4;
        if (lbl_80626DC4 >= 0x8000)
            lbl_80626DC4 = 1;
        pRegistry->pClasses[i].key.parts.generation = lbl_80626DC4;
    }
    for (int i = 0; i < pRegistry->numVariables; ++i) {
        pRegistry->pVariables[i].name.pString = pBlob + pRegistry->pVariables[i].name.offset;
        ++lbl_80626DC4;
        if (lbl_80626DC4 >= 0x8000)
            lbl_80626DC4 = 1;
        pRegistry->pVariables[i].key.parts.generation = lbl_80626DC4;
    }

    LinkClient(lbl_806AA89C, &pRegistry->link);
    return RESULT_OK;
}

// Expires cached handles before unlinking the published tables.
Result System::Unsubscribe(void* pInterface)
{
    Registry* pRegistry = (Registry*)pInterface;
    for (int i = 0; i < pRegistry->numFunctions; ++i)
        pRegistry->pFunctions[i].key.value = -1;
    for (int i = 0; i < pRegistry->numClasses; ++i)
        pRegistry->pClasses[i].key.value = -1;
    for (int i = 0; i < pRegistry->numVariables; ++i)
        pRegistry->pVariables[i].key.value = -1;
    UnlinkClient(lbl_806AA89C, &pRegistry->link);
    return RESULT_OK;
}

// Dispatches to every subscriber of a registered function.
Result Function::CallFast(FunctionHandle* pFunctionHandle, void* pParameters)
{
    Result result = pFunctionHandle->Valid();
    if (result < 0)
        return result;
    FunctionEntry* pEntry = (FunctionEntry*)pFunctionHandle->mpPrivate;
    FunctionClient* pClient = pEntry->pClients;
    if (!pClient)
        return RESULT_ERR_UNUSED;
    do {
        pClient->pClientFunc((Parameter*)pParameters, pClient->pClientData);
        pClient = pClient->pNext;
    } while (pClient);
    return result;
}

// Registers a function callback under the interface lock.
Result Function::Subscribe(FunctionHandle* pFunctionHandle, FunctionClient* pFunctionClient)
{
    System::Lock();
    Result result = SubscribeFast(pFunctionHandle, pFunctionClient);
    System::Unlock();
    return result;
}

// Adds the callback to the resolved function's subscriber list.
Result Function::SubscribeFast(FunctionHandle* pFunctionHandle, FunctionClient* pFunctionClient)
{
    Result result = pFunctionHandle->Valid();
    if (result < 0)
        return result;
    FunctionEntry* pEntry = (FunctionEntry*)pFunctionHandle->mpPrivate;
    LinkClient(pEntry->pClients, pFunctionClient);
    return RESULT_OK;
}

// Removes the callback from the resolved function's subscriber list.
Result Function::UnsubscribeFast(FunctionHandle* pFunctionHandle, FunctionClient* pFunctionClient)
{
    Result result = pFunctionHandle->Valid();
    if (result < 0)
        return result;
    FunctionEntry* pEntry = (FunctionEntry*)pFunctionHandle->mpPrivate;
    UnlinkClient(pEntry->pClients, pFunctionClient);
    return RESULT_OK;
}

// Constructs a class instance under the interface lock.
Result Class::CreateInstance(ClassHandle* pClassHandle, void* pMemberData, Class** ppClass)
{
    System::Lock();
    Result result = CreateInstanceFast(pClassHandle, pMemberData, ppClass);
    System::Unlock();
    return result;
}

// Allocates an instance, runs its constructor subscribers, and sends initial member data.
Result Class::CreateInstanceFast(ClassHandle* pClassHandle, void* pMemberData, Class** ppClass)
{
    *ppClass = 0;
    Result result = pClassHandle->Valid();
    if (result < 0)
        return result;
    ClassData* pData = (ClassData*)lbl_806AA8A0->Alloc(sizeof(ClassData), NULLALLOCTVP);
    if (!pData)
        return RESULT_ERR_MEM;

    pData->pMemberClients = 0;
    pData->refCount = 1;
    pData->pDestructorClients = 0;
    pData->pEntry = (ClassEntry*)pClassHandle->mpPrivate;
    Class* pInstance = (Class*)pData;
    Parameter* pParameters = (Parameter*)pMemberData;
    for (ClassConstructorClient* pClient = pData->pEntry->pClients; pClient; pClient = pClient->pNext)
        pClient->pClientFunc(pInstance, pParameters, pClient->pClientData);
    pData->SendParameters(pParameters);
    *ppClass = pInstance;
    return RESULT_OK;
}

// Notifies destructor subscribers and drops the instance owner's reference.
Result Class::Release()
{
    System::Lock();
    Result result = ReleaseFast();
    System::Unlock();
    return result;
}

// Lets destructor subscribers see the instance before the owner drops its reference.
Result Class::ReleaseFast()
{
    ClassData* pData = (ClassData*)this;
    ClassDestructorClient* pClient = pData->pDestructorClients;
    while (pClient) {
        ClassDestructorClient* pNext = pClient->pNext;
        pClient->pClientFunc(this, pClient->pClientData);
        pClient = pNext;
    }
    if (--pData->refCount == 0)
        lbl_806AA8A0->Free(pData, 0);
    return RESULT_OK;
}

// Returns the number of references keeping the instance alive.
Result Class::GetRefCount(int* pRefCount)
{
    *pRefCount = ((ClassData*)this)->refCount;
    return RESULT_OK;
}

// Keeps the instance alive for another owner or callback subscription.
Result Class::AddRef()
{
    ++((ClassData*)this)->refCount;
    return RESULT_OK;
}

// Frees the instance when the last reference goes away.
Result Class::DecRef()
{
    ClassData* pData = (ClassData*)this;
    if (--pData->refCount == 0)
        lbl_806AA8A0->Free(pData, 0);
    return RESULT_OK;
}

// Publishes member data under the interface lock.
Result Class::SetMemberData(void* pMemberData)
{
    System::Lock();
    Result result = SetMemberDataFast(pMemberData);
    System::Unlock();
    return result;
}

// Publishes the parameters to existing member-data subscribers.
Result Class::SetMemberDataFast(void* pMemberData)
{
    ((ClassData*)this)->SendParameters((Parameter*)pMemberData);
    return RESULT_OK;
}

// Registers a callback for new instances of the resolved class.
Result Class::SubscribeConstructorFast(ClassHandle* pClassHandle, ClassConstructorClient* pClient)
{
    Result result = pClassHandle->Valid();
    if (result < 0)
        return result;
    ClassEntry* pEntry = (ClassEntry*)pClassHandle->mpPrivate;
    LinkClient(pEntry->pClients, pClient);
    return RESULT_OK;
}

// Stops construction notifications for this callback.
Result Class::UnsubscribeConstructorFast(ClassHandle* pClassHandle, ClassConstructorClient* pClient)
{
    Result result = pClassHandle->Valid();
    if (result < 0)
        return result;
    ClassEntry* pEntry = (ClassEntry*)pClassHandle->mpPrivate;
    UnlinkClient(pEntry->pClients, pClient);
    return RESULT_OK;
}

// Keeps the instance alive while its destruction callback is registered.
Result Class::SubscribeDestructorFast(ClassDestructorClient* pClient)
{
    ClassData* pData = (ClassData*)this;
    LinkClient(pData->pDestructorClients, pClient);
    ++pData->refCount;
    return RESULT_OK;
}

// Removes the destruction callback and drops the reference it held.
Result Class::UnsubscribeDestructorFast(ClassDestructorClient* pClient)
{
    ClassData* pData = (ClassData*)this;
    UnlinkClient(pData->pDestructorClients, pClient);
    if (--pData->refCount == 0)
        lbl_806AA8A0->Free(pData, 0);
    return RESULT_OK;
}

// Keeps the instance alive while its member-data callback is registered.
Result Class::SubscribeMemberDataFast(MemberDataClient* pClient)
{
    ClassData* pData = (ClassData*)this;
    LinkClient(pData->pMemberClients, pClient);
    ++pData->refCount;
    return RESULT_OK;
}

// Removes the member-data callback and drops the reference it held.
Result Class::UnsubscribeMemberDataFast(MemberDataClient* pClient)
{
    ClassData* pData = (ClassData*)this;
    UnlinkClient(pData->pMemberClients, pClient);
    if (--pData->refCount == 0)
        lbl_806AA8A0->Free(pData, 0);
    return RESULT_OK;
}

// Updates a shared variable under the interface lock.
Result GlobalVariable::Set(GlobalVariableHandle* pHandle, void* pGlobalVariable)
{
    System::Lock();
    Result result = SetFast(pHandle, pGlobalVariable);
    System::Unlock();
    return result;
}

// Notifies subscribers only when the shared value changes.
Result GlobalVariable::SetFast(GlobalVariableHandle* pHandle, void* pGlobalVariable)
{
    Result result = pHandle->Valid();
    if (result >= 0) {
        VariableEntry* pEntry = (VariableEntry*)pHandle->mpPrivate;
        const Parameter* pValue = (Parameter*)pGlobalVariable;
        if (pValue->iVal == pEntry->value.iVal)
            return RESULT_OK;
        GlobalVariableClient* pClient = pEntry->pClients;
        pEntry->value = *pValue;
        for (; pClient; pClient = pClient->pNext)
            pClient->pClientFunc(&pEntry->value, pClient->pClientData);
    }
    return result;
}

// Registers for changes and immediately delivers the current value.
Result GlobalVariable::SubscribeFast(GlobalVariableHandle* pHandle, GlobalVariableClient* pClient)
{
    Result result = pHandle->Valid();
    if (result < 0)
        return result;
    VariableEntry* pEntry = (VariableEntry*)pHandle->mpPrivate;
    LinkClient(pEntry->pClients, pClient);
    pClient->pClientFunc(&pEntry->value, pClient->pClientData);
    return RESULT_OK;
}

// Removes the callback for future changes to the shared variable.
Result GlobalVariable::UnsubscribeFast(GlobalVariableHandle* pHandle, GlobalVariableClient* pClient)
{
    Result result = pHandle->Valid();
    if (result < 0)
        return result;
    VariableEntry* pEntry = (VariableEntry*)pHandle->mpPrivate;
    UnlinkClient(pEntry->pClients, pClient);
    return RESULT_OK;
}

} // namespace Csis
