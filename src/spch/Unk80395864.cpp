// The game's side of the speech library: the calls it makes into the game, and the Csis events that
// queue speech.
#include "spch.h"

#include <csis/csis.h>
#include <string.h>

// One entry of the Csis interface table in a speech database.
struct SPCHInterface {
    Csis::InterfaceId id; // The name is stored as an offset until the database is registered.
    Csis::FunctionHandle handle;
    Csis::FunctionClient client;
};

// Returns the table for the game to fill in before speech starts.
SPCHHostCallbacks* SPCH_GetHostCallbacks(void) {
    return &gSpchHost;
}

// Queues the speech event a Csis call stands for, with a copy of the call's parameters.
void iSPCH_CsisCb(Csis::Parameter* parameters, void* clientData) {
    unsigned int spec = (unsigned int)clientData;
    VoxEvent* event = iSPCH_FindEvent((EventSpec*)&spec);
    if (event != 0) {
        int size = event->parmCount * 4;
        unsigned int* pack = (unsigned int*)iSPCH_MemAlloc(size + 4);
        if (pack != 0) {
            pack[0] = spec;
            memcpy(pack + 1, parameters, size);
            if (iSPCH_AddEvent(pack) == 0) {
                iSPCH_MemFree(pack);
            }
        }
    }
}

// Subscribes every event of a speech database to the Csis function of the same name.
void iSPCH_InitCsis(void* data) {
    VoxData* voxData = (VoxData*)data;
    if (voxData != 0 && voxData->interfaceOffset != 0 && voxData->registered == 0) {
        SPCHInterface* interfaces = (SPCHInterface*)((char*)voxData + voxData->interfaceOffset);
        char* names = (char*)(interfaces + voxData->eventCount);
        for (int i = 0; i < voxData->eventCount; i++) {
            interfaces[i].id.pString = names + (int)interfaces[i].id.pString;
            interfaces[i].handle.Set(&interfaces[i].id);
            Csis::FunctionClient* client = &interfaces[i].client;
            client->pClientFunc = iSPCH_CsisCb;
            VoxEvent* event = (VoxEvent*)((char*)voxData + iSPCH_GetTableOffset(voxData->eventOffsets, i));
            client->pClientData = (void*)iSPCH_PackEventSpec(voxData->bankKey, voxData->dataId, event->eventId);
            Csis::Function::Subscribe(&interfaces[i].handle, client);
        }
        voxData->registered = 1;
    }
}
