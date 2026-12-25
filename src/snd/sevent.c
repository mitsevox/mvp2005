// Both SN maps place the AEMS 1 compatibility callbacks in sevent.o.
#include "snd/cmn/sndevents.h"

// The game's AEMS 1 classes, while they are hooked up.
Snd::A1cSystemDesc *gpA1cSystemDesc = 0;
// Where their subscriptions are allocated.
EA::Allocator::IAllocator *gpA1cAllocator = 0;
// Nothing reads this one.
int gUnk806251EC = 1;

namespace Snd {

// Sends changed CSIS member values to the legacy AEMS event handler.
void A1cMemberDataCallBack(Csis::Parameter *parameters, void *clientData) {
    A1cInstance *instance = (A1cInstance *)clientData;
    Csis::Function::CallFast(&instance->definition->onMemberData, parameters);
}

// Runs the legacy teardown before releasing this instance's subscriptions.
void A1cDestructorCallBack(Csis::Class *instance, void *clientData) {
    A1cInstance *subscription = (A1cInstance *)clientData;
    A1cClass *definition = subscription->definition;
    Csis::Function::CallFast(&definition->onDestroy, 0);
    if (definition->hasMemberData) {
        instance->AddRef();
        instance->UnsubscribeMemberDataFast(&subscription->memberData);
    }
    instance->AddRef();
    instance->UnsubscribeDestructorFast(&subscription->destructor);
    gpA1cAllocator->Free(subscription, 0);
}

// Installs the legacy per-instance subscriptions and delivers the initial member values.
void A1cConstructorCallBack(Csis::Class *instance, Csis::Parameter *parameters, void *clientData) {
    A1cClass *definition = (A1cClass *)clientData;
    A1cInstance *subscription = (A1cInstance *)gpA1cAllocator->Alloc(sizeof(A1cInstance), NULLALLOCTVP);
    if (subscription) {
        if (definition->hasConstructor) {
            Csis::Function::CallFast(&definition->onConstruct, 0);
        }
        if (definition->hasMemberData) {
            Csis::Function::CallFast(&definition->onMemberData, parameters);
        }
        subscription->definition = definition;
        if (definition->hasMemberData) {
            subscription->memberData.pClientData = subscription;
            subscription->memberData.pClientFunc = A1cMemberDataCallBack;
            instance->SubscribeMemberDataFast(&subscription->memberData);
            instance->DecRef();
        }
        subscription->destructor.pClientData = subscription;
        subscription->destructor.pClientFunc = A1cDestructorCallBack;
        instance->SubscribeDestructorFast(&subscription->destructor);
        instance->DecRef();
    }
}

// Resolves the packed interface names before registering the legacy event constructors.
int Aems::AddAems1CompatibilitySystem(void *data) {
    A1cSystemDesc *system = (A1cSystemDesc *)data;
    gpA1cSystemDesc = system;
    A1cClass *classes = (A1cClass *)(system + 1);
    system->classes = classes;
    int i = 0;
    Csis::System::GetAllocator(&gpA1cAllocator);
    Csis::System::Lock();
    for (; i < gpA1cSystemDesc->classCount; ++i) {
        A1cClass *definition = &classes[i];
        definition->classId.pString =
            (const char *)((unsigned int)definition->classId.pString + (unsigned int)data);
        if (definition->classHandle.SetFast(&definition->classId) >= 0) {
            if (definition->hasConstructor) {
                definition->constructorId.pString =
                    (const char *)((unsigned int)definition->constructorId.pString + (unsigned int)data);
                definition->onConstruct.SetFast(&definition->constructorId);
            }
            if (definition->hasMemberData) {
                definition->memberDataId.pString =
                    (const char *)((unsigned int)definition->memberDataId.pString + (unsigned int)data);
                definition->onMemberData.SetFast(&definition->memberDataId);
            }
            if (definition->hasDestructor) {
                definition->destructorId.pString =
                    (const char *)((unsigned int)definition->destructorId.pString + (unsigned int)data);
                definition->onDestroy.SetFast(&definition->destructorId);
            }
            definition->constructor.pClientFunc = A1cConstructorCallBack;
            definition->constructor.pClientData = definition;
            Csis::Class::SubscribeConstructorFast(&definition->classHandle, &definition->constructor);
        }
    }
    Csis::System::Unlock();
    return 0;
}

// Unregisters the compatibility class constructors and releases the active system references.
int Aems::RemoveAems1CompatibilitySystem() {
    if (!gpA1cSystemDesc) {
        return -4;
    }
    A1cClass *classes = gpA1cSystemDesc->classes;
    int i = 0;
    Csis::System::Lock();
    for (; i < gpA1cSystemDesc->classCount; ++i) {
        Csis::Class::UnsubscribeConstructorFast(&classes[i].classHandle, &classes[i].constructor);
    }
    Csis::System::Unlock();
    gpA1cSystemDesc = 0;
    gpA1cAllocator = 0;
    return 0;
}

}
