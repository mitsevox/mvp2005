#ifndef SNDEVENTS_H
#define SNDEVENTS_H

#include <csis/csis.h>

namespace Snd {

// In progress. The AEMS 1 compatibility class record starts with its CSIS handles.
struct A1cClass {
    Csis::ClassHandle classHandle;
    Csis::FunctionHandle onConstruct;
    Csis::FunctionHandle onMemberData;
    Csis::FunctionHandle onDestroy;
    Csis::ClassConstructorClient constructor;
    unsigned char hasConstructor;
    unsigned char hasMemberData;
    unsigned char hasDestructor;
    unsigned char pad33; // The byte before the interface identifiers is unresolved.
    Csis::InterfaceId classId;
    Csis::InterfaceId constructorId;
    Csis::InterfaceId memberDataId;
    Csis::InterfaceId destructorId;
};

// In progress. Each compatibility instance starts with its originating class.
struct A1cInstance {
    A1cClass *definition;
    Csis::MemberDataClient memberData;
    Csis::ClassDestructorClient destructor;
};

// In progress. The event compatibility header points to the registered class table.
struct A1cSystemDesc {
    unsigned char pad00[0xA]; // Header data outside registration and teardown.
    unsigned short classCount;
    A1cClass *classes;
};

class Aems {
public:
    static int AddAems1CompatibilitySystem(void *data);
    static int RemoveAems1CompatibilitySystem();
};

void A1cMemberDataCallBack(Csis::Parameter *parameters, void *clientData);

}

#endif
