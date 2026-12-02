// Both SN maps place the AEMS 1 compatibility callbacks in sevent.o.
#include "snd/cmn/sndevents.h"

namespace Snd {

// Sends changed CSIS member values to the legacy AEMS event handler.
void A1cMemberDataCallBack(Csis::Parameter *parameters, void *clientData) {
    A1cInstance *instance = (A1cInstance *)clientData;
    Csis::Function::CallFast(&instance->definition->onMemberData, parameters);
}

}
