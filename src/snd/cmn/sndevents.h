#ifndef SNDEVENTS_H
#define SNDEVENTS_H

#include <csis/csis.h>

namespace Snd {

// In progress. The AEMS 1 compatibility class record starts with its CSIS handles.
struct A1cClass {
    Csis::ClassHandle classHandle;
    Csis::FunctionHandle onConstruct;
    Csis::FunctionHandle onMemberData;
};

// In progress. Each compatibility instance starts with its originating class.
struct A1cInstance {
    A1cClass *definition;
};

void A1cMemberDataCallBack(Csis::Parameter *parameters, void *clientData);

}

#endif
